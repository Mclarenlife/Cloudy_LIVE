#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
sdk="$1"
out="$2"
mkdir -p "$out/Frameworks" "$out/Resources"
for name in stage air; do
  "$sdk/bin/matc" -p desktop -a metal -o "$out/Resources/$name.filamat" "native/$name.mat"
done
xcrun clang++ -std=c++20 -DNDEBUG -O3 -fobjc-arc -arch arm64 -mmacosx-version-min=14.0 \
  -isystem "$sdk/include" -dynamiclib native/Stage.mm -L"$sdk/lib/arm64" \
  -lfilament -lbackend -lfilabridge -lfilaflat -lutils -libl -lgeometry -labseil -lsmol-v -lbluevk -lbluegl -lzstd \
  -framework Cocoa -framework Metal -framework QuartzCore -framework CoreVideo -framework IOKit \
  -framework OpenGL -framework CoreGraphics -framework CoreFoundation -framework Foundation \
  -install_name @rpath/LiveStage.dylib -o "$out/Frameworks/LiveStage.dylib"
