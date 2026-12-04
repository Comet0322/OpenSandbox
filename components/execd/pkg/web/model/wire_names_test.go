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

package model

import "testing"

// The security-scan renames of these identifiers must not change what goes
// over the wire; pin the strings clients and the init container rely on.
func TestRenamedConstantsKeepTheirWireNames(t *testing.T) {
	if ApiAccessTicketHeader != "X-EXECD-ACCESS-TOKEN" {
		t.Errorf("ApiAccessTicketHeader = %q", ApiAccessTicketHeader)
	}
	if PTYWebSocketTicketPrefix != "base64url.bearer.execd.opensandbox." {
		t.Errorf("PTYWebSocketTicketPrefix = %q", PTYWebSocketTicketPrefix)
	}
}
