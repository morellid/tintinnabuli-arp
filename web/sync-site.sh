#!/bin/sh
# Copies the Web build into the site: Pages builds Jekyll but not WebAssembly, so
# the build output is committed. CI rebuilds it and fails if the copy is stale.
#
#   web/sync-site.sh [build-web/web]
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$here/docs/assets/arp"
cp "${1:-build-web/web}/tinti.wasm" "$here/docs/assets/arp/tinti.wasm"
chmod 644 "$here/docs/assets/arp/tinti.wasm"
