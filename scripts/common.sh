#!/usr/bin/env bash
# Shared helpers for build/run scripts. Sourced, not executed.

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SERVER_SRC="$ROOT"
SERVER_BUILD="$ROOT/build"
SERVER_BIN="$SERVER_BUILD/Server"
CLIENT_SRC="$ROOT/client"
CLIENT_BUILD="$CLIENT_SRC/build"
CLIENT_BIN="$CLIENT_BUILD/client"
PORT=10086
HOST=127.0.0.1

cmake_build() {
  local src="$1"
  local out="$2"
  local target="$3"
  mkdir -p "$out"
  cmake -S "$src" -B "$out" -DCMAKE_BUILD_TYPE=Debug
  cmake --build "$out" --target "$target" -j
}

port_pids() {
  lsof -nP -tiTCP:"$PORT" -sTCP:LISTEN 2>/dev/null || true
}

is_our_server() {
  local pid="$1"
  local cmd
  cmd="$(ps -p "$pid" -o comm= 2>/dev/null || true)"
  case "$cmd" in
    *Server) return 0 ;;
    *) return 1 ;;
  esac
}

# 探测 HOST:PORT 是否已经在接受 TCP 连接。
# nc -z 会先连上再立刻断开。服务器会把这次探测当成普通客户端，
# 探测关闭后就会打印“客户端已正常断开连接。”
wait_for_port() {
  local i
  for i in $(seq 1 50); do
    if nc -z "$HOST" "$PORT" >/dev/null 2>&1; then
      return 0
    fi
    sleep 0.1
  done
  return 1
}

stop_our_server() {
  local pid
  local pids
  pids="$(port_pids)"
  if [[ -z "$pids" ]]; then
    return 0
  fi
  for pid in $pids; do
    if is_our_server "$pid"; then
      kill "$pid" 2>/dev/null || true
    else
      echo "Port $PORT is occupied by PID $pid ($(ps -p "$pid" -o comm= 2>/dev/null || echo unknown))." >&2
      echo "Stop that process first, then retry." >&2
      return 1
    fi
  done
  for _ in $(seq 1 30); do
    if [[ -z "$(port_pids)" ]]; then
      return 0
    fi
    sleep 0.1
  done
  echo "Failed to free port $PORT." >&2
  return 1
}
