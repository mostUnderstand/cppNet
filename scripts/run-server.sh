#!/usr/bin/env bash
set -euo pipefail

# shellcheck source=common.sh
source "$(cd "$(dirname "$0")" && pwd)/common.sh"

"$ROOT/scripts/build.sh" server
stop_our_server

echo "==> Starting Server"
echo "==> 接下来会用一次短连接探测 ${HOST}:${PORT} 是否已开始监听。"
echo "    探测连上后会立刻断开，所以服务器可能打印：客户端已正常断开连接。"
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
