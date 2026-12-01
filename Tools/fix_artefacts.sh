#!/bin/sh
# Keeps build-xcode/OnyxRig_artefacts usable around Xcode "Archive".
#
# During Archive, Xcode replaces the bundles in the artefacts folder with symlinks into its
# ArchiveIntermediates folder, and deletes that folder when the archive is done. The dangling
# symlinks then make every later build of that configuration fail with
# "unable to create directory ...". This script is run by the CPU-specific schemes:
#
#   fix_artefacts.sh clean   <artefacts dir>                       (before every build)
#       removes dangling symlinks so the build can create real bundles again
#   fix_artefacts.sh restore <artefacts dir> <configuration> <archive path>   (after Archive)
#       replaces the symlinks of that configuration with real copies taken from the archive
set -u
MODE="${1:-}"; ART="${2:-}"
[ -d "$ART" ] || exit 0

remove_dangling() {
  find "$1" -type l 2>/dev/null | while read -r L; do
    if [ ! -e "$L" ]; then rm -f "$L" && echo "fix_artefacts: removed dangling link ${L#$ART/}"; fi
  done
}

case "$MODE" in
  clean)
    remove_dangling "$ART"
    ;;
  restore)
    CFG="${3:-}"; ARCHIVE="${4:-}"
    DIR="$ART/$CFG"
    [ -n "$CFG" ] && [ -d "$DIR" ] || exit 0
    for pair in "Standalone:Onyx Rig.app" "VST3:Onyx Rig.vst3" "AU:Onyx Rig.component"; do
      SUB=${pair%%:*}; NAME=${pair#*:}
      SRC=$(find "$ARCHIVE/Products" -maxdepth 3 -name "$NAME" 2>/dev/null | head -1)
      [ -n "$SRC" ] || continue
      mkdir -p "$DIR/$SUB"
      rm -rf "$DIR/$SUB/$NAME"
      ditto "$SRC" "$DIR/$SUB/$NAME" && echo "fix_artefacts: restored $CFG/$SUB/$NAME from the archive"
    done
    remove_dangling "$DIR"
    ;;
  *)
    echo "usage: fix_artefacts.sh clean <artefacts dir> | restore <artefacts dir> <configuration> <archive path>"; exit 2 ;;
esac
exit 0
