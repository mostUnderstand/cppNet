#!/usr/bin/env bash
set -euo pipefail

# shellcheck source=common.sh
source "$(cd "$(dirname "$0")" && pwd)/common.sh"

target="${1:-all}"

case "$target" in
  server)
    echo "==> Building Server..."
    cmake_build "$SERVER_SRC" "$SERVER_BUILD" Server
    ;;
  client)
    echo "==> Building client..."
    cmake_build "$CLIENT_SRC" "$CLIENT_BUILD" client
    ;;
  all)
    echo "==> Building Server..."
    cmake_build "$SERVER_SRC" "$SERVER_BUILD" Server
    echo "==> Building client..."
    cmake_build "$CLIENT_SRC" "$CLIENT_BUILD" client
    ;;
  *)
    echo "Usage: $0 [all|server|client]" >&2
    exit 1
    ;;
esac

echo "==> Build finished."
