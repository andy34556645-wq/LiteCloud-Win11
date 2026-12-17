#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

for tool in gcc g++ nasm make python3 emcc curl; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    echo "Missing required tool: $tool. Rebuild the Codespace container." >&2
    exit 1
  fi
done

make codespace

start_if_missing() {
  local url="$1"
  local marker="$2"
  shift 2
  if curl --silent --fail "$url" | grep --quiet "$marker"; then
    echo "Already running: $url"
    return
  fi
  nohup "$@" >/tmp/litecloud-$(basename "$url").log 2>&1 </dev/null &
}

start_if_missing "http://127.0.0.1:8080/health" 'litecloud-codespace-proxy' \
  python3 server/codespace_proxy.py --host 0.0.0.0 --port 8080
start_if_missing "http://127.0.0.1:8000/" '<title>LiteCloud</title>' \
  python3 -m http.server 8000 --directory client --bind 0.0.0.0

for attempt in $(seq 1 30); do
  if curl --silent --fail http://127.0.0.1:8080/health | grep --quiet 'litecloud-codespace-proxy' \
    && curl --silent --fail http://127.0.0.1:8000/ | grep --quiet '<title>LiteCloud</title>'; then
    echo "LiteCloud preview is ready. Ports 8000 and 8080 are private Codespaces forwards."
    exit 0
  fi
  sleep 1
done

echo "LiteCloud services did not become ready; inspect /tmp/litecloud-*.log." >&2
exit 1
