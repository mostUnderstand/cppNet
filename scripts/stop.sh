#!/usr/bin/env bash
set -euo pipefail

# shellcheck source=common.sh
source "$(cd "$(dirname "$0")" && pwd)/common.sh"

if [[ -z "$(port_pids)" ]]; then
  echo "No Server is listening on ${HOST}:${PORT}."
  exit 0
fi

stop_our_server
echo "Server stopped."
