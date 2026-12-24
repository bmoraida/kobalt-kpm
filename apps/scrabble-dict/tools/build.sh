#!/usr/bin/env bash
# Cross-build the Kindle package in the pinned kobuild SDK image (Qt 6, hard-float).
# Output: build/scrabble-dict_<version>_kindlehf.kpkg
set -euo pipefail
image=ghcr.io/nicoverbruggen/kobuild@sha256:58a7e2d54140e69d58a114d1324fe3a26a74ca57d6f85220a09316bb1d83ac28
root=$(cd "$(dirname "$0")/.." && pwd)
if [ "${1:-}" != --inside ]; then
    exec docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" -e HOME=/tmp \
        -v "$root:/work" --workdir /work "$image" bash /work/tools/build.sh --inside
fi

build=/work/build/kindle
stage=/work/build/stage
app=$stage/scrabble-dict
cmake -S /work -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=/sdk/qt/lib/cmake/Qt6/qt.toolchain.cmake -DQT_HOST_PATH=/sdk/qt-host
cmake --build "$build" --parallel

rm -rf "$stage"
mkdir -p "$app/bin" "$app/lib" "$app/plugins/platforms" "$app/launcher" "$app/assets" "$stage/scriptlets"
strip=/sdk/x-tools/$CROSS_TC/bin/$CROSS_TC-strip
cp "$build/scrabble-dict" "$build/preflight" "$build/power-bridge" "$build/repaint" "$app/bin/"
cp "$build/libqkindle.so" "$app/plugins/platforms/"
# Dereference symlinks: Kindle USB storage does not support them.
for name in libQt6Core.so.6 libQt6Gui.so.6 libQt6Widgets.so.6; do
    cp -L "/sdk/qt/lib/$name" "$app/lib/$name"
done
for name in libstdc++.so.6 libgcc_s.so.1 libatomic.so.1; do
    cp -L "$("/sdk/x-tools/$CROSS_TC/bin/$CROSS_TC-g++" -print-file-name=$name)" "$app/lib/$name"
done
cp -L /sdk/runtime/lib/libz.so.1 "$app/lib/libz.so.1"
"$strip" --strip-unneeded "$app"/bin/* "$app"/lib/* "$app"/plugins/platforms/*
printf '[Paths]\nPrefix=..\nLibraries=lib\nPlugins=plugins\n' >"$app/bin/qt.conf"

cp "$build/words.txt" /work/assets/*.ttf /work/assets/OFL.txt /work/data/NOTICE.md \
    /work/data/definitions.tsv /work/data/WORDNET-LICENSE.txt "$app/assets/"
cp /work/LICENSE /work/LICENSE.kobalt "$app/"
cp /work/launcher/{launch.sh,supervisor.sh,check-model.sh,check-storage.sh} "$app/launcher/"
cp /work/assets/cover.png "$app/launcher/"
cp /work/launcher/ScrabbleDict.sh "$stage/scriptlets/"
cp /work/packaging/kpm/{manifest.json,install.sh,uninstall.sh,launch.sh} "$stage/"
chmod 755 "$app"/bin/{scrabble-dict,preflight,power-bridge,repaint} "$app"/launcher/*.sh "$stage"/scriptlets/*.sh "$stage"/*.sh

version=$(sed -n 's/.*"version": \[\([0-9, ]*\)\].*/\1/p' "$stage/manifest.json" | tr -d ' ' | tr , .)
package=/work/build/scrabble-dict_${version}_kindlehf.kpkg
tar -C "$stage" --owner=0 --group=0 --sort=name --mtime='2000-01-01 00:00:00 UTC' \
    -cf - manifest.json install.sh uninstall.sh launch.sh scriptlets scrabble-dict | gzip -n >"$package"
echo "$package"
