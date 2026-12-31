#!/bin/bash
# Build Cloudy with the integrated Now Playing pane on Apple Silicon.
set -euo pipefail
cd "$(dirname "$0")"
here="$PWD"
root="$(cd .. && pwd)"
build="$root/build"
cache="$build/cloudy-tools"
revision=dbc108249d9fa4986c467bfce9d77cf30b5b0931
if [[ "$(uname -s)" != Darwin || "$(uname -m)" != arm64 ]]; then
  echo "请在 Apple Silicon Mac 上使用原生终端运行。" >&2
  exit 1
fi
xcrun --find clang++ >/dev/null
mkdir -p "$cache"
tmp="$(mktemp -d "$build/cloudy-stage.XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
download() {
  local url="$1" sum="$2" file="$tmp/archive.tgz"
  curl -fLSs --retry 3 "$url" -o "$file"
  echo "$sum  $file" | shasum -a 256 -c -
  tar -xzf "$file" -C "$tmp"
}
if [[ -z "${FILAMENT_SDK:-}" ]]; then
  FILAMENT_SDK="$cache/filament-1.82.0"
  if [[ ! -x "$FILAMENT_SDK/bin/matc" ]]; then
    download https://github.com/google/filament/releases/download/v1.82.0/filament-v1.82.0-mac.tgz \
      7e2b8e2994321b5d3b0bccdda72aec64851de95566cdb64409fc6288d79eaf61
    mv "$tmp/filament" "$FILAMENT_SDK"
  fi
fi
if [[ "$(GOTOOLCHAIN=local go env GOVERSION 2>/dev/null || true)" != go1.27.5 ]]; then
  if [[ ! -x "$cache/go1.27.5/bin/go" ]]; then
    download https://dl.google.com/go/go1.27.5.darwin-arm64.tar.gz \
      fc3e42ad253316ca380b8c79650e5949a2070035240bcba14020400eef19d2b0
    mv "$tmp/go" "$cache/go1.27.5"
  fi
  export PATH="$cache/go1.27.5/bin:$PATH"
fi
export GOTOOLCHAIN=local GOWORK=off
upstream="${CLOUDY_SOURCE:-$cache/cloudy}"
if [[ -z "${CLOUDY_SOURCE:-}" ]]; then
  if [[ ! -d "$upstream/.git" ]]; then
    /usr/bin/git init -q "$upstream"
    /usr/bin/git -C "$upstream" remote add origin https://github.com/nya-owo/cloudy.git
  fi
  if ! /usr/bin/git -C "$upstream" cat-file -e "$revision^{commit}" 2>/dev/null; then
    /usr/bin/git -C "$upstream" fetch --depth 1 --filter=blob:none origin "$revision"
  fi
  # Fetch all selected blobs in one batch in this private dependency cache.
  if [[ ! -e "$upstream/.git/ready-$revision" ]]; then
    /usr/bin/git -C "$upstream" sparse-checkout set --no-cone '/go.*' '/main.go' '/mygo.json' '/drive/' '/internal/' '/resources/' '/docs/ui.md' '/AGENTS.md' '/LICENSE' '/NEXT_VERSION' '/scripts/'
    /usr/bin/git -C "$upstream" checkout --detach "$revision"
    touch "$upstream/.git/ready-$revision"
  fi
fi
# Read only committed files. Keep the upstream index and working tree intact.
src="$tmp/source"
mkdir "$src"
(
  cd "$upstream"
  export GIT_INDEX_FILE="$tmp/cloudy.index"
  /usr/bin/git read-tree "$revision"
  /usr/bin/git ls-tree -rz --name-only "$revision" -- AGENTS.md LICENSE NEXT_VERSION main.go mygo.json go.mod go.sum internal drive resources docs/ui.md scripts |
    /usr/bin/git checkout-index --prefix="$src/" --stdin -z
)
cd "$src"
GIT_CEILING_DIRECTORIES="$tmp" /usr/bin/git apply --no-index "$here/cloudy.patch"
grep -q 'case paneConcert:' internal/app/ui_nowplaying.go
cp "$here"/overlay/*.go internal/app/
cp "$here"/beat/*.go internal/beat/
cp "$here"/player/*.go internal/player/
if [[ "${1:-}" == "--test" ]]; then
  xcrun clang++ -std=c++20 -isystem "$FILAMENT_SDK/include" "$here/native/ShowTest.cpp" -o "$tmp/show-test"
  "$tmp/show-test"
  go vet -buildvcs=false ./internal/...
  go test -buildvcs=false -trimpath ./internal/app ./internal/beat -run 'Test(CmdNumberChoosesTab|NowPlayingTabsStayPut|Concert|CornersKeepToFour|HoversTakeTheSet|MenusHaveIconsOrNone|AnalysisFitsSmallestWindow)' -count=5
fi
app="$tmp/Cloudy.app"
out="$app/Contents"
mkdir -p "$out/MacOS" "$out/Resources"
go build -buildvcs=false -trimpath -ldflags '-s -w' -o "$out/MacOS/Cloudy" .
bash "$here/native.sh" "$FILAMENT_SDK" "$out"
cp "$here/Info.plist" "$out/"
cp resources/icon{,-mac}.png "$out/Resources/"
cp LICENSE "$out/Resources/Cloudy-LICENSE"
cp "$FILAMENT_SDK/LICENSE" "$out/Resources/Filament-LICENSE"
cp "$here/NOTICE" "$out/Resources/"
icons="$tmp/Cloudy.iconset"
mkdir "$icons"
for px in 16 32 128 256 512; do
  sips -z "$px" "$px" resources/icon-mac.png --out "$icons/icon_${px}x${px}.png" >/dev/null
  sips -z "$((2*px))" "$((2*px))" resources/icon-mac.png --out "$icons/icon_${px}x${px}@2x.png" >/dev/null
done
iconutil -c icns "$icons" -o "$out/Resources/Cloudy.icns"
codesign --force -s - "$out/Frameworks/LiveStage.dylib"
codesign --force -s - "$app"
codesign --verify --deep --strict "$app"
cd "$build"
if [[ -e Cloudy.app ]]; then mv Cloudy.app "$tmp/previous.app"; fi
mv "$app" Cloudy.app
echo "$build/Cloudy.app"
