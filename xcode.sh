#!/bin/sh
# Generates the Xcode project (build-xcode/OnyxRig.xcodeproj) and opens it.
# Pick the CPU with the scheme (e.g. "OnyxRig_All - Intel"); each scheme uses these configurations:
#   Debug_AppleSilicon / Release_AppleSilicon  -> arm64
#   Debug_Intel        / Release_Intel         -> x86_64
#   Debug_Universal    / Release_Universal     -> arm64 + x86_64
# Usage: ./xcode.sh [--no-open]
set -e
cd "$(dirname "$0")"
if [ ! -f ThirdParty/JUCE/CMakeLists.txt ]; then
  git clone --depth 1 --branch 8.0.9 https://github.com/juce-framework/JUCE.git ThirdParty/JUCE
fi
command -v cmake >/dev/null || { echo "cmake required: brew install cmake"; exit 1; }
OPEN=1
for a in "$@"; do
  case "$a" in
    --no-open) OPEN=0 ;;
    universal|arm64|x86_64|intel|native)
      echo "Note: the CPU is chosen per build configuration inside Xcode (argument '$a' ignored)." ;;
  esac
done
cmake -B build-xcode -G Xcode
# CPU-specific schemes: "<target> - Apple Silicon / Intel / Universal"
python3 Tools/make_schemes.py build-xcode
echo "Xcode project: build-xcode/OnyxRig.xcodeproj"
[ "$OPEN" = 1 ] && open build-xcode/OnyxRig.xcodeproj
exit 0
