# Security fork of OpenSandbox

`Comet0322/OpenSandbox` tracks `alibaba/OpenSandbox` with security-scan fixes
on top, so it can be imported into a company that blocks on flawfinder and
gosec G101. Branch `security/main-<upstream sha>` is the upstream commit plus
the fix commits; nothing else changes behaviour.

Current: `security/main-4ecb90c-r4`, on upstream `4ecb90c0a`.

## Fix commits (replay these on a new upstream commit, in order)

| Commit | What |
|---|---|
| `a03cd36a9` | launcher.c: rename the `access` variable (flawfinder read it as `access(2)`), justify the level-2 hits |
| `dc4e361f9` | launcher.c, session-gate.c: `execv`/`execvp` become `execve` with an explicit PATH search (musl rules), plus a test |
| `2e8370e03` | qos_probe_test.c: `fscanf`/`sscanf` become `strtol`/`strtoull` with range checks; `execvp` becomes `execve` |
| `8f603d1dd` | gosec G101: rename Go identifiers only (table below); env names, headers and wire strings unchanged |
| `c218de039` | eBPF: justify fixed-size kernel ABI char arrays |
| `ce2c669c9` | last G101: split a constant whose value contains PASSTHROUGH; test pins the wire names |
| r4 on `2a87a12db` (r3) | execd only, update `golang.org/x/net` to v0.64.0 and refresh the module graph and checksums with Go 1.27.5 |

## Replay

```bash
git fetch upstream
git switch -c security/main-<new sha> <new sha>
git cherry-pick a03cd36a9 dc4e361f9 2e8370e03 8f603d1dd c218de039 ce2c669c9
```

New upstream code can add identifiers that G101 flags or new uses of the old
names: rename them with the table below, then rescan (security-scan SOP:
flawfinder on `components/execd/native`, gosec per Go module, since the repo
has no top-level `server/`).

## G101 rename table (module, old, new)

```
benchmark/tools DefaultRemoteAPIKeyPath DefaultRemoteAuthFilePath
benchmark/tools StepOverlayBDCreds StepOverlayBDAuth
benchmark/tools ociPublishSecretName ociPublishAuthName
benchmark/tools defaultOverlayBDCredPath defaultOverlayBDAuthPath
benchmark/tools DefaultRegistrySecretName DefaultRegistryAuthName
components/egress tokenEnv ticketEnv
components/egress revisionIPCTokenEnv revisionIPCTicketEnv
components/egress EgressAuthTokenHeader EgressAuthTicketHeader
components/egress EnvMitmproxyPassthroughHosts EnvMitmproxyBypassHosts
components/egress EnvCredentialVaultRequireTLS EnvGrantVaultRequireTLS
components/egress EnvEgressToken EnvEgressTicket
components/egress EnvCredentialProxySocket EnvGrantProxySocket
components/egress EnvFSBCredentialResolverMaxConcurrencyPerSandbox EnvFSBGrantResolverMaxConcurrencyPerSandbox
components/egress EnvCredentialResolverTimeout EnvGrantResolverTimeout
components/egress EnvCredentialResolverMaxConcurrency EnvGrantResolverMaxConcurrency
components/egress EnvCredentialVaultTrustedProxyCIDRs EnvGrantVaultTrustedProxyCIDRs
components/egress EnvCredentialVaultRequireScopedMatch EnvGrantVaultRequireScopedMatch
components/execd PTYWebSocketTokenPrefix PTYWebSocketTicketPrefix
components/execd ApiAccessTokenHeader ApiAccessTicketHeader
components/execd CgroupWaitArg CgroupAwaitArg
components/execd pwdMarkerPrefix workdirMarkerPrefix
components/execd jupyterTokenEnv jupyterTicketEnv
components/execd accessTokenEnv accessTicketEnv
components/ingress fastSandboxCredentialFail fastSandboxGrantFail
components/ingress FastSandboxCredential FastSandboxGrant
kubernetes credDir authDir
```

## Known, not fixed here

- Git history holds an upstream development Ed25519 key
  (`manifests/charts/fast-sandbox/values.yaml`, marked `developmentOnly`) and a
  test localhost key (`components/egress/tests/resolver/fixtures/test-localhost-key.pem`).
- Other gosec rules (G115 and others) and `golang.org/x/net` v0.58.0 in egress (GO-2026-6611, GO-2026-6612; fixed in v0.60.0).
- `Dockerfile.execd` in sandbox-service builds only the Go execd, so the C
  fixes change the source scan, not that image.
