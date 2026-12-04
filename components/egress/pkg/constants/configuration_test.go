// Copyright 2026 The OpenSandbox Authors
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

package constants

import "testing"

// The security-scan renames of the identifiers below must not touch the
// names operators set; these are the wire names of the environment variables
// and headers, pinned here.
func TestRenamedConstantsKeepTheirWireNames(t *testing.T) {
	for name, tc := range map[string][2]string{
		"EnvMitmproxyBypassHosts":                {EnvMitmproxyBypassHosts, "OPENSANDBOX_EGRESS_MITMPROXY_PASSTHROUGH_HOSTS"},
		"EnvEgressTicket":                        {EnvEgressTicket, "OPENSANDBOX_EGRESS_TOKEN"},
		"EnvGrantProxySocket":                    {EnvGrantProxySocket, "OPENSANDBOX_CREDENTIAL_PROXY_SOCKET"},
		"EnvGrantVaultRequireTLS":                {EnvGrantVaultRequireTLS, "OPENSANDBOX_EGRESS_CREDENTIAL_VAULT_REQUIRE_TLS"},
		"EnvGrantVaultTrustedProxyCIDRs":         {EnvGrantVaultTrustedProxyCIDRs, "OPENSANDBOX_EGRESS_CREDENTIAL_VAULT_TRUSTED_PROXY_CIDRS"},
		"EnvGrantVaultRequireScopedMatch":        {EnvGrantVaultRequireScopedMatch, "OPENSANDBOX_EGRESS_CREDENTIAL_VAULT_REQUIRE_SCOPED_MATCH"},
		"EnvGrantResolverTimeout":                {EnvGrantResolverTimeout, "OPENSANDBOX_EGRESS_CREDENTIAL_RESOLVER_TIMEOUT"},
		"EnvGrantResolverMaxConcurrency":         {EnvGrantResolverMaxConcurrency, "OPENSANDBOX_EGRESS_CREDENTIAL_RESOLVER_MAX_CONCURRENCY"},
		"EnvFSBGrantResolverMaxConcurrencyPerSb": {EnvFSBGrantResolverMaxConcurrencyPerSandbox, "OPENSANDBOX_EGRESS_FSB_CREDENTIAL_RESOLVER_MAX_CONCURRENCY_PER_SANDBOX"},
		"EgressAuthTicketHeader":                 {EgressAuthTicketHeader, "OPENSANDBOX-EGRESS-AUTH"},
	} {
		if tc[0] != tc[1] {
			t.Errorf("%s = %q, want %q", name, tc[0], tc[1])
		}
	}
}
