#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ ! -x build/Cloudy.app/Contents/MacOS/Cloudy ]]; then
  bash cloudy-mac/build.sh
fi
if pgrep -x Cloudy >/dev/null; then
  echo "如果打开的是原版，请先用 ⌘Q 完全退出 Cloudy，再运行此文件。"
fi
open "$PWD/build/Cloudy.app"
