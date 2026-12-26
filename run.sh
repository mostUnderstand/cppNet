#!/usr/bin/env bash
set -euo pipefail

# One-click: build Server + client, start Server, then run client.
# Usage:
#   ./run.sh          build and run Server + client
#   ./run.sh build    build only
#   ./run.sh server   build and run Server in the foreground
#   ./run.sh client   build and run client (waits for Server)
#   ./run.sh stop     stop Server

ROOT="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=scripts/common.sh
source "$ROOT/scripts/common.sh"

cmd="${1:-run}"

case "$cmd" in
  build)
    exec "$ROOT/scripts/build.sh" all
    ;;
  server)
    exec "$ROOT/scripts/run-server.sh"
    ;;
  client)
    exec "$ROOT/scripts/run-client.sh"
    ;;
  stop)
    exec "$ROOT/scripts/stop.sh"
    ;;
  run)
    ;;
  *)
    echo "Usage: $0 [run|build|server|client|stop]" >&2
    exit 1
    ;;
esac

"$ROOT/scripts/build.sh" all
stop_our_server

LOG_FILE="$SERVER_BUILD/server.log"
mkdir -p "$SERVER_BUILD"
: > "$LOG_FILE"

echo "==> Starting Server (log: $LOG_FILE)"
echo "==> 接下来会用一次短连接探测 ${HOST}:${PORT} 是否已开始监听。"
echo "    探测连上后会立刻断开，所以服务器日志里可能出现：客户端已正常断开连接。"
"$SERVER_BIN" >>"$LOG_FILE" 2>&1 &
SERVER_PID=$!

cleanup() {
  if kill -0 "$SERVER_PID" 2>/dev/null; then
    kill "$SERVER_PID" 2>/dev/null || true
    wait "$SERVER_PID" 2>/dev/null || true
  fi
}
trap cleanup EXIT INT TERM

if ! wait_for_port; then
  echo "Server failed to start. Log:" >&2
  cat "$LOG_FILE" >&2 || true
  exit 1
fi

echo "==> Server listening on ${HOST}:${PORT}"
echo "==> Starting client. Type a message and press Enter."
echo "    客户端启动前也会再探测一次端口，服务器可能再打印一次断开日志。"
echo

set +e
"$CLIENT_BIN"
client_status=$?
set -e

echo
echo "==> Server log:"
cat "$LOG_FILE" || true
exit "$client_status"
