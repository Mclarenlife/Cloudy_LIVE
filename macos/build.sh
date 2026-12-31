#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
[[ "$(uname -s)" == Darwin ]] || { echo "请在 macOS 上构建。" >&2; exit 1; }
node_bin=$(node -p 'process.execPath')
version=$(node -v)
archs=$(lipo -archs "$node_bin")
if otool -L "$node_bin" | grep -E '^[[:space:]]' | grep -Ev '^[[:space:]]+(/System/|/usr/lib/)' ; then
  echo "这个 Node.js 依赖外部动态库，请使用 nodejs.org 的独立 macOS 安装包。" >&2
  exit 1
fi
mkdir -p build/Cloudy.iconset
license="build/node-$version-LICENSE"
if [[ ! -s "$license" ]]; then
  curl -fsSL --retry 2 "https://raw.githubusercontent.com/nodejs/node/$version/LICENSE" -o "$license.tmp"
  mv "$license.tmp" "$license"
fi
cache="$PWD/build/ModuleCache"
swift -module-cache-path "$cache" macos/icon.swift
slices=()
for arch in $archs; do
  swiftc -O -swift-version 5 -parse-as-library -target "$arch-apple-macos13.0" \
    -module-cache-path "$cache" macos/main.swift macos/SystemAudio.swift -o "build/CloudyLive-$arch"
  slices+=("build/CloudyLive-$arch")
done

# Assemble in a clean directory so obsolete assets cannot survive a rebuild.
stage=$(mktemp -d "$PWD/build/package.XXXXXXXX")
app="$stage/Cloudy LIVE.app"
base="$app/Contents"
res="$base/Resources"
mkdir -p "$base/MacOS" "$base/Helpers" "$res/node_modules" "$res/dist" "$res/macos"
lipo -create "${slices[@]}" -output "$base/MacOS/CloudyLive"
cp macos/Info.plist "$base/"
plutil -replace CFBundleShortVersionString -string "$(node -p 'require("./package.json").version')" "$base/Info.plist"
iconutil -c icns build/Cloudy.iconset -o "$res/Cloudy.icns"
cp "$node_bin" "$base/Helpers/node"
cp "$license" "$res/Node-LICENSE.txt"
cp server.js package.json "$res/"
cp macos/service.mjs "$res/macos/"
cp -RL node_modules/ws "$res/node_modules/"
cp -R dist/assets dist/index.html dist/*.svg dist/afterglow.mp3 "$res/dist/"
codesign --force --sign - "$base/Helpers/node"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
if [[ -e "build/Cloudy LIVE.app" ]]; then
  mv "build/Cloudy LIVE.app" "$stage/previous.app"
fi
mv "$app" build/
if [[ -d "$stage/previous.app" ]]; then
  # Only the old generated bundle is removed, after the replacement is signed.
  /bin/rm -r "$stage/previous.app"
fi
rmdir "$stage"
echo "build/Cloudy LIVE.app ($archs)"
