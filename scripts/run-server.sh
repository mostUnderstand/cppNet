#!/usr/bin/env bash
set -euo pipefail

# shellcheck source=common.sh
source "$(cd "$(dirname "$0")" && pwd)/common.sh"

"$ROOT/scripts/build.sh" server
stop_our_server

echo "==> Starting Server"
"$SERVER_BIN" &
SERVER_PID=$!

cleanup() {
  if kill -0 "$SERVER_PID" 2>/dev/null; then
    kill "$SERVER_PID" 2>/dev/null || true
    wait "$SERVER_PID" 2>/dev/null || true
  fi
}
trap cleanup EXIT INT TERM

if ! wait_for_port; then
  echo "Server failed to listen on ${HOST}:${PORT}." >&2
  exit 1
fi

echo "==> Server listening on ${HOST}:${PORT}"
wait "$SERVER_PID"
