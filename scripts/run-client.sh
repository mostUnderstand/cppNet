#!/usr/bin/env bash
set -euo pipefail

# shellcheck source=common.sh
source "$(cd "$(dirname "$0")" && pwd)/common.sh"

"$ROOT/scripts/build.sh" client

echo "==> Waiting for Server on ${HOST}:${PORT}..."
if ! wait_for_port; then
  echo "Server is not listening on ${HOST}:${PORT}. Start Server first." >&2
  exit 1
fi

echo "==> Starting client"
exec "$CLIENT_BIN"
