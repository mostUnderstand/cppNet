#!/usr/bin/env bash
set -euo pipefail

# shellcheck source=common.sh
source "$(cd "$(dirname "$0")" && pwd)/common.sh"

"$ROOT/scripts/build.sh" client

echo "==> Waiting for Server on ${HOST}:${PORT}..."
echo "==> 等待期间会用一次短连接探测该端口。"
echo "    探测连上后会立刻断开，所以服务器可能打印：客户端已正常断开连接。"
if ! wait_for_port; then
  echo "Server is not listening on ${HOST}:${PORT}. Start Server first." >&2
  exit 1
fi

echo "==> Starting client"
exec "$CLIENT_BIN"
