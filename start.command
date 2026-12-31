#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
app="build/Cloudy LIVE.app"
if [[ ! -d "$app" ]]; then
  export PATH="/usr/local/bin:/opt/homebrew/bin:$PATH"
  if ! command -v node >/dev/null || ! command -v pnpm >/dev/null || ! xcrun --find swiftc >/dev/null; then
    echo "请先安装 Node.js 22.12+、pnpm 11 和 Xcode 命令行工具。详见 README.md。"
    exit 1
  fi
  pnpm install --frozen-lockfile
  pnpm run build:mac
fi
open "$app"
