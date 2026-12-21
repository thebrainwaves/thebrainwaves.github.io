#!/bin/bash
# Run from an extracted BH_3 folder. Requires Xcode command line tools and CMake.
set -euo pipefail
cd "$(dirname "$0")"
if [[ "$(uname -s)" != Darwin ]]; then echo 'Build this target on a Mac.' >&2; exit 1; fi
root="$PWD"
build="$root/build-mac"
dep="$root/Source/JUCE"
pin=d6181bde38d858c283c3b7bf699ce6340c050b5d
if [[ ! -f "$dep/CMakeLists.txt" ]]; then
  git clone --depth 1 --branch 8.0.8 https://github.com/juce-framework/JUCE.git "$dep"
  [[ "$(git -C "$dep" rev-parse HEAD)" = "$pin" ]]
fi
cmake -S "$root/Source/Pulse" -B "$build" -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' \
      -DJUCE_DIR="$dep" -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build "$build" --parallel 3 --target PulseFold_AU PulseFold_VST3 PulseFold_Standalone verifySynth
mkdir -p "$build/checks"
(cd "$build/checks" && "$build/verifySynth" 2>&1 | tee Processor.txt)
grep -q 'PASS Named sound and snapshot recall' "$build/checks/Processor.txt"
grep -q 'PASS Bank D and stereo performance' "$build/checks/Processor.txt"
out="$build/PulseFold_artefacts/Release"
dest="$build/distribution/BH_3"
mkdir -p "$dest/Tests" "$dest/Source"
for item in VST3/BH_3.vst3 AU/BH_3.component Standalone/BH_3.app; do
  p="$out/$item"
  plutil -lint "$p/Contents/Info.plist"
  lipo "$p/Contents/MacOS/BH_3" -archs
  lipo "$p/Contents/MacOS/BH_3" -verify_arch arm64 x86_64
  codesign --force --sign - --timestamp=none "$p"
  codesign --verify --strict --verbose=2 "$p"
  ditto "$p" "$dest/$(basename "$p")"
  codesign --verify --strict "$dest/$(basename "$p")"
done
cp "$build/checks/Processor.txt" "$dest/Tests/"
cp -R "$root/Source/Pulse" "$dest/Source/"
cp "$root/Source/verify.cpp" "$root/Source/JUCE-LICENSE.md" "$dest/Source/"
cp "$root/build-mac.sh" "$root/COPYING.txt" "$root/BH_3 Play.als" "$dest/"
cp -R "$root/Presets" "$dest/"
for name in "BH_3-Manual-Mac.pdf" "Mac Guide.txt"; do
  if [[ -f "$root/$name" ]]; then cp "$root/$name" "$dest/"; fi
done
echo 'Both CPU architectures verified in each of the three bundles.'
ditto -c -k --keepParent --norsrc "$dest" "$root/BH_3-1.2-macOS-Universal.zip"
shasum -a 256 "$root/BH_3-1.2-macOS-Universal.zip"

