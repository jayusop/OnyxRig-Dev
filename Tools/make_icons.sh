#!/bin/sh
# Renders Resources/Icon.svg into Resources/Icon_1024.png, Icon_512.png and OnyxRig.icns.
# Needs a built OnyxTool (./build.sh builds it). Re-run ./build.sh afterwards so the bundles pick it up.
set -e
cd "$(dirname "$0")/.."
TOOL=$(ls build-*/OnyxTool_artefacts/Release/OnyxTool 2>/dev/null | head -1)
[ -x "$TOOL" ] || { echo "OnyxTool not built yet: run ./build.sh first"; exit 1; }
"$TOOL" icon Resources
iconutil -c icns Resources/OnyxRig.iconset -o Resources/OnyxRig.icns
rm -rf Resources/OnyxRig.iconset
echo "icons: Resources/Icon_1024.png Icon_512.png OnyxRig.icns"
