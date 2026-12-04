/*
 * Copyright 2026 The OpenSandbox Authors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * opensandbox-session-gate is the last fail-closed barrier before a session
 * workload executes. bubblewrap's --block-fd treats EOF as success, so it
 * cannot be the authorization boundary by itself.
 *
 * The helper announces that it is blocked over an inherited SOCK_SEQPACKET
 * socket. execd authenticates the sender with SCM_CREDENTIALS, validates its
 * host PID and network namespace, and then sends the exact READY frame.
 * EOF, a short/long frame, an invalid descriptor, or any socket error exits
 * without ever executing the workload.
 */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define GATE_FAILURE 125
#define EXEC_FAILURE 126

static const char waiting_frame[] = "OPENSANDBOX_SESSION_WAITING_V1";
static const char ready_frame[] = "OPENSANDBOX_SESSION_READY_V1";

static int parse_fd(const char *value)
{
    char *end = NULL;
    long parsed;

    errno = 0;
    parsed = strtol(value, &end, 10);
    if (errno != 0 || end == value || *end != '\0' ||
        parsed < 3 || parsed > INT_MAX)
        return -1;
    return (int)parsed;
}

static void fail_closed(int control_fd, int exec_fd)
{
    if (control_fd >= 0)
        (void)close(control_fd);
    if (exec_fd >= 0 && exec_fd != control_fd)
        (void)close(exec_fd);
    _exit(GATE_FAILURE);
}

/*
 * Run the workload with execve(2) and no shell. The command is the caller's
 * own: execd hands it over through argv, so it cannot be a fixed path. A
 * name without a slash is looked up in PATH the way execvp(3) does under
 * musl (the static builds): EACCES is remembered while the search goes on,
 * ENOENT and ENOTDIR move to the next entry, any other error stops it, and
 * a file the kernel will not run (ENOEXEC) is an error rather than a script
 * handed to /bin/sh. Only returns on failure, with errno set.
 *
 * Keep in sync with exec_command in launcher.c.
 */
extern char **environ;

#define EXEC_DEFAULT_PATH \
    "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin"

static void exec_command(const char *file, char *const argv[])
{
    const char *dirs;
    /* Every write goes through snprintf with sizeof, and truncation is checked. */
    char candidate[PATH_MAX]; /* flawfinder: ignore */
    int saw_eacces = 0;
    size_t file_len = strlen(file);

    if (file_len == 0) {
        errno = ENOENT;
        return;
    }
    if (strchr(file, '/') != NULL) {
        execve(file, argv, environ);
        return;
    }
    if (file_len > NAME_MAX) {
        errno = ENAMETOOLONG;
        return;
    }

    /* PATH is the workload's own environment and decides only where its command
       is found, as for execvp(3); the result is passed to execve and nothing else. */
    dirs = getenv("PATH"); /* flawfinder: ignore */
    if (dirs == NULL)
        dirs = EXEC_DEFAULT_PATH;
    errno = ENOENT;
    for (;;) {
        size_t dir_len = strcspn(dirs, ":");
        int len;

        /* An empty entry is the current directory. */
        if (dir_len == 0)
            len = snprintf(candidate, sizeof(candidate), "%s", file);
        else
            len = snprintf(candidate, sizeof(candidate), "%.*s/%s",
                           (int)dir_len, dirs, file);
        if (len < 0 || (size_t)len >= sizeof(candidate)) {
            errno = ENAMETOOLONG;
        } else {
            execve(candidate, argv, environ);
            if (errno == EACCES)
                saw_eacces = 1;
            else if (errno != ENOENT && errno != ENOTDIR &&
                     errno != ENAMETOOLONG)
                return;
        }
        if (dirs[dir_len] == '\0')
            break;
        dirs += dir_len + 1;
    }
    if (saw_eacces)
        errno = EACCES;
}

int main(int argc, char **argv)
{
    int control_fd;
    int exec_fd;
    int socket_type = 0;
    socklen_t socket_type_len = sizeof(socket_type);
    /* recv is bounded by sizeof(incoming); the spare byte shows an overlong frame. */
    char incoming[sizeof(ready_frame)]; /* flawfinder: ignore */
    ssize_t received;
    ssize_t sent;

    if (argc < 5 || strcmp(argv[3], "--") != 0)
        fail_closed(-1, -1);

    control_fd = parse_fd(argv[1]);
    exec_fd = parse_fd(argv[2]);
    if (control_fd < 0 || exec_fd < 0 || control_fd == exec_fd)
        fail_closed(control_fd, exec_fd);

    if (fcntl(control_fd, F_GETFD) < 0)
        fail_closed(control_fd, exec_fd);
    if (fcntl(exec_fd, F_GETFD) < 0)
        fail_closed(control_fd, exec_fd);
    /*
     * bubblewrap starts this helper through /proc/self/fd/<exec_fd>. Once
     * main is running the executable is already mapped, so close that
     * descriptor before the workload handshake to avoid leaking it onward.
     */
    if (close(exec_fd) != 0)
        fail_closed(control_fd, -1);
    if (getsockopt(control_fd, SOL_SOCKET, SO_TYPE,
                   &socket_type, &socket_type_len) < 0 ||
        socket_type != SOCK_SEQPACKET)
        fail_closed(control_fd, -1);

    /*
     * execd interrupts a run by signalling the workload's process group.
     * Without a group of its own the workload stays in bubblewrap's, and
     * bubblewrap takes SIGINT's default action, which ends the session. Do
     * this before announcing, so the group exists once execd knows the PID.
     */
    if (setpgid(0, 0) != 0)
        fail_closed(control_fd, -1);

    sent = send(control_fd, waiting_frame, sizeof(waiting_frame) - 1,
                MSG_NOSIGNAL);
    if (sent != (ssize_t)(sizeof(waiting_frame) - 1))
        fail_closed(control_fd, -1);

    /*
     * The buffer has room for one byte beyond the expected payload. This
     * makes overlong seqpacket messages observably different from READY.
     */
    received = recv(control_fd, incoming, sizeof(incoming), 0);
    if (received != (ssize_t)(sizeof(ready_frame) - 1) ||
        memcmp(incoming, ready_frame, sizeof(ready_frame) - 1) != 0)
        fail_closed(control_fd, -1);

    if (close(control_fd) != 0)
        _exit(GATE_FAILURE);

    exec_command(argv[4], &argv[4]);
    _exit(EXEC_FAILURE);
}
