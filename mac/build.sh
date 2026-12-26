#!/bin/bash
# Delvehollow für den Mac bauen: Delvehollow.app aus demselben Spielcode wie die Android-Fassung.
# Grafik: OpenGL ES 3.0 über ANGLE auf Metal. Ton: Core Audio. Fenster und Eingabe: Cocoa (mac/src/MacApp.mm).
#
#   mac/build.sh [--angle ORDNER] [--arch "arm64 x86_64"] [--out ORDNER] [--dev] [--dmg] [--sign NAME]
#
#   --angle ORDNER   Ordner mit libEGL.dylib und libGLESv2.dylib von ANGLE (sonst: Umgebungsvariable ANGLE_DIR, sonst wird
#                    auf diesem Mac gesucht, siehe find_angle unten)
#   --arch "..."     Prozessoren, für die gebaut wird (Vorgabe: alle, die die ANGLE-Bibliotheken enthalten)
#   --out ORDNER     Zielordner (Vorgabe: build/mac neben dem Projektordner bzw. im Projektordner)
#   --dev            Entwickler-Build mit den Test-Befehlen (dev/DevHook.inc), eigener Name und eigene Spielstände
#   --dmg            zusätzlich das Speicherabbild Delvehollow-Mac-v<Version>.dmg zum Weitergeben erzeugen
#   --sign NAME      Zertifikat zum Signieren (Vorgabe "-": ohne Entwicklerkonto, nur für den eigenen Gebrauch signiert)
#
# Gebraucht werden nur die Command Line Tools von Xcode (clang, lipo, codesign). Siehe mac/ANLEITUNG-MAC.md.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
GAME="$ROOT/app/src/main/cpp"
ASSETS="$ROOT/app/src/main/assets"

ANGLE="${ANGLE_DIR:-}"
ARCHS=""
OUT=""
DEV=0
DMG=0
SIGN="-"
while [ $# -gt 0 ]; do
  case "$1" in
    --angle) ANGLE="$2"; shift 2 ;;
    --arch) ARCHS="$2"; shift 2 ;;
    --out) OUT="$2"; shift 2 ;;
    --dev) DEV=1; shift ;;
    --dmg) DMG=1; shift ;;
    --sign) SIGN="$2"; shift 2 ;;
    *) echo "Unbekannte Angabe: $1" >&2; exit 2 ;;
  esac
done

# ----- Version aus app/build.gradle (versionName "2.27") -----
VERSION="$(sed -n 's/.*versionName[[:space:]]*"\([0-9.]*\)".*/\1/p' "$ROOT/app/build.gradle" | head -1)"
BUILDNO="$(sed -n 's/.*versionCode[[:space:]]*\([0-9][0-9]*\).*/\1/p' "$ROOT/app/build.gradle" | head -1)"
[ -n "$VERSION" ] || VERSION="0.0"
[ -n "$BUILDNO" ] || BUILDNO="0"

# ----- ANGLE finden -----
# Reihenfolge: Angabe (--angle bzw. ANGLE_DIR), der Ordner build/angle neben bzw. im Projektordner, vcpkg (VCPKG_ROOT bzw.
# VCPKG_INSTALLATION_ROOT), dann Programme auf diesem Mac, die ANGLE mitbringen (Electron-Programme wie Visual Studio Code,
# der Android-Emulator). Für die Weitergabe am besten dieselben Bibliotheken wie der Workflow: die aus dem Electron-Release,
# abgelegt in build/angle (siehe mac/ANLEITUNG-MAC.md).
has_angle() { [ -f "$1/libEGL.dylib" ] && [ -f "$1/libGLESv2.dylib" ]; }
find_angle() {
  local d
  for d in "$ROOT/../build/angle" "$ROOT/build/angle"; do
    if has_angle "$d"; then (cd "$d" && pwd); return 0; fi
  done
  for d in "${VCPKG_ROOT:-/nonexistent}"/installed/*-osx-dynamic*/lib "${VCPKG_INSTALLATION_ROOT:-/nonexistent}"/installed/*-osx-dynamic*/lib; do
    if has_angle "$d"; then echo "$d"; return 0; fi
  done
  for d in /Applications/*.app/Contents/Frameworks/"Electron Framework.framework"/Versions/A/Libraries; do
    if has_angle "$d" && lipo -archs "$d/libGLESv2.dylib" 2>/dev/null | grep -q x86_64 && lipo -archs "$d/libGLESv2.dylib" | grep -q arm64; then echo "$d"; return 0; fi
  done
  for d in /Applications/*.app/Contents/Frameworks/"Electron Framework.framework"/Versions/A/Libraries \
           "${ANDROID_HOME:-$HOME/Library/Android/sdk}/emulator/lib64/gles_angle"; do
    if has_angle "$d"; then echo "$d"; return 0; fi
  done
  return 1
}
if [ -z "$ANGLE" ]; then ANGLE="$(find_angle || true)"; fi
if [ -z "$ANGLE" ] || ! has_angle "$ANGLE"; then
  echo "ANGLE nicht gefunden (libEGL.dylib und libGLESv2.dylib). Ordner mit --angle angeben, siehe mac/ANLEITUNG-MAC.md." >&2
  exit 1
fi
ANGLE_ARCHS="$(lipo -archs "$ANGLE/libGLESv2.dylib")"
if [ -z "$ARCHS" ]; then
  for a in arm64 x86_64; do case " $ANGLE_ARCHS " in *" $a "*) ARCHS="$ARCHS $a" ;; esac; done
fi
ARCHS="$(echo $ARCHS)"
for a in $ARCHS; do
  case " $ANGLE_ARCHS " in *" $a "*) ;; *) echo "ANGLE in $ANGLE enthält $a nicht (nur: $ANGLE_ARCHS)" >&2; exit 1 ;; esac
done

if [ -z "$OUT" ]; then
  if [ -d "$ROOT/../build" ]; then OUT="$ROOT/../build/mac"; else OUT="$ROOT/build/mac"; fi
fi
if [ "$DEV" = 1 ]; then APPNAME="Delvehollow Dev"; BUNDLEID="com.example.delvehollow.dev.mac"; OUT="$OUT-dev"
else APPNAME="Delvehollow"; BUNDLEID="com.example.delvehollow.mac"; fi
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"
OBJ="$OUT/obj"
APP="$OUT/$APPNAME.app"
echo "Delvehollow $VERSION ($BUILDNO) für macOS: $ARCHS"
echo "ANGLE: $ANGLE ($ANGLE_ARCHS)"
echo "Ziel:  $APP"

CXX="${CXX:-/usr/bin/clang++}"
CC="${CC:-/usr/bin/clang}"
# ältestes macOS, auf dem das Programm läuft: mindestens 11.0 bzw. das, was die ANGLE-Bibliotheken verlangen
ANGLE_MINOS="$(otool -l "$ANGLE/libGLESv2.dylib" | awk '/LC_BUILD_VERSION/ { f = 1 } f && /minos/ { print $2; f = 0 }' | sort -t. -k1,1n -k2,2n | tail -1)"
MINOS="${MACOSX_DEPLOYMENT_TARGET:-$(printf '%s\n' 11.0 "${ANGLE_MINOS:-11.0}" | sort -t. -k1,1n -k2,2n | tail -1)}"
echo "macOS: ab $MINOS"
DEFS="-DDVH_MAC"
[ "$DEV" = 1 ] && DEFS="$DEFS -DDVH_DEV=1"
INC="-I$HERE/compat -I$HERE/khronos -I$GAME -I$GAME/core"
# Spielcode wie unter Android: -O2 ohne zusammengefasste Rechenschritte, damit das Gelände aus einem Seed bitgleich entsteht
GAMEFLAGS="-std=c++17 ${DVH_OPT:--O2} -ffp-contract=off -fno-strict-aliasing -fwrapv -fvisibility=hidden"
WARN="-Wno-deprecated-declarations"

BINS=""
for arch in $ARCHS; do
  mkdir -p "$OBJ/$arch"
  T="-arch $arch -mmacosx-version-min=$MINOS"
  echo "[$arch] Spiel ..."
  # ab 2.33 nach Aufgabe aufgeteilt (dieselben Dateien wie in app/src/main/cpp/CMakeLists.txt), gleichzeitig übersetzt
  GAMEOBJ=()
  PIDS=""
  for part in main world renderer player entities inventory ui audio save multiplayer achievements shots; do
    "$CXX" $T $GAMEFLAGS $DEFS $INC $WARN -include "$HERE/compat/dvh_mac_prefix.h" -c "$GAME/$part.cpp" -o "$OBJ/$arch/$part.o" &
    PIDS="$PIDS $!"
    GAMEOBJ+=("$OBJ/$arch/$part.o")
  done
  "$CC" $T -O2 -w -c "$GAME/third_party/stb_vorbis.c" -o "$OBJ/$arch/stb_vorbis.o"
  "$CXX" $T -std=c++17 -O2 -fobjc-arc $DEFS $INC -I"$HERE/src" -c "$HERE/src/MacApp.mm" -o "$OBJ/$arch/MacApp.o"
  "$CXX" $T -std=c++17 -O2 $DEFS $INC -I"$HERE/src" -c "$HERE/src/MacPlatform.cpp" -o "$OBJ/$arch/MacPlatform.o"
  "$CXX" $T -std=c++17 -O2 $DEFS $INC -I"$HERE/src" -c "$HERE/src/MacAudio.cpp" -o "$OBJ/$arch/MacAudio.o"
  for p in $PIDS; do wait "$p"; done
  echo "[$arch] Binden ..."
  "$CXX" $T -o "$OBJ/$arch/Delvehollow" "${GAMEOBJ[@]}" "$OBJ/$arch/stb_vorbis.o" "$OBJ/$arch/MacApp.o" "$OBJ/$arch/MacPlatform.o" "$OBJ/$arch/MacAudio.o" \
    -L"$ANGLE" -lEGL -lGLESv2 \
    -framework Cocoa -framework QuartzCore -framework GameController -framework AudioToolbox -framework AudioUnit -framework CoreAudio \
    -framework CoreGraphics -framework Foundation -Wl,-headerpad_max_install_names
  # die ANGLE-Bibliotheken liegen im Programmpaket unter Contents/Frameworks
  for lib in libEGL.dylib libGLESv2.dylib; do
    old="$(otool -L "$OBJ/$arch/Delvehollow" | awk -v l="$lib" 'index($1, l) { print $1 }' | head -1)"
    [ -n "$old" ] && install_name_tool -change "$old" "@executable_path/../Frameworks/$lib" "$OBJ/$arch/Delvehollow"
  done
  BINS="$BINS $OBJ/$arch/Delvehollow"
done

# ----- Programmpaket -----
rm -rf "${APP:?}"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Frameworks" "$APP/Contents/Resources"
lipo -create $BINS -output "$APP/Contents/MacOS/Delvehollow"
for lib in libEGL.dylib libGLESv2.dylib; do
  args=""
  for a in $ARCHS; do args="$args -extract $a"; done
  if [ "$(echo $ANGLE_ARCHS | wc -w)" -gt 1 ]; then lipo "$ANGLE/$lib" $args -output "$APP/Contents/Frameworks/$lib"
  else cp "$ANGLE/$lib" "$APP/Contents/Frameworks/$lib"; fi
  chmod 755 "$APP/Contents/Frameworks/$lib"
done
cp -R "$ASSETS" "$APP/Contents/Resources/assets"
find "$APP/Contents/Resources/assets" -name '.DS_Store' -delete
[ -f "$HERE/Delvehollow.icns" ] && cp "$HERE/Delvehollow.icns" "$APP/Contents/Resources/Delvehollow.icns"
[ -f "$HERE/LIZENZEN.txt" ] && cp "$HERE/LIZENZEN.txt" "$APP/Contents/Resources/LIZENZEN.txt"
sed -e "s/@VERSION@/$VERSION/g" -e "s/@BUILD@/$BUILDNO/g" -e "s/@BUNDLEID@/$BUNDLEID/g" -e "s/@APPNAME@/$APPNAME/g" -e "s/@MINOS@/$MINOS/g" \
  "$HERE/Info.plist.in" > "$APP/Contents/Info.plist"
printf 'APPL????' > "$APP/Contents/PkgInfo"

# ----- signieren (ohne Entwicklerkonto: "-"; Apple-Chips starten nur signierte Programme) -----
codesign --force --sign "$SIGN" --timestamp=none "$APP/Contents/Frameworks/libEGL.dylib" "$APP/Contents/Frameworks/libGLESv2.dylib"
codesign --force --sign "$SIGN" --timestamp=none "$APP"
codesign --verify --deep --strict "$APP"
echo "Fertig: $APP ($(lipo -archs "$APP/Contents/MacOS/Delvehollow"))"

# ----- Speicherabbild zum Weitergeben: das Programm, ein Verweis auf den Ordner Programme und eine kurze Anleitung -----
# (bewusst keine ZIP: Die Workflows für APK und Xbox nehmen die letzte ZIP am Release als Projekt-ZIP.)
if [ "$DMG" = 1 ]; then
  D="$OUT/Delvehollow-Mac-v$VERSION.dmg"
  STAGE="$OUT/dmg"
  rm -rf "${STAGE:?}" "${D:?}"
  mkdir -p "$STAGE"
  cp -R "$APP" "$STAGE/"
  ln -s /Applications "$STAGE/Programme"
  [ -f "$HERE/LIESMICH.txt" ] && cp "$HERE/LIESMICH.txt" "$STAGE/LIESMICH.txt"
  # Auf den Mac-Rechnern von GitHub scheitert hdiutil gelegentlich mit "Resource busy" (ein Systemdienst greift gerade auf das
  # Abbild zu); ein neuer Versuch gelingt dann in der Regel. Deshalb bis zu fünf Versuche mit wachsender Pause.
  DMG_OK=0
  for TRY in 1 2 3 4 5; do
    if hdiutil create -quiet -volname "Delvehollow $VERSION" -srcfolder "$STAGE" -ov -fs HFS+ -format UDZO "$D"; then
      DMG_OK=1
      break
    fi
    echo "hdiutil ist gescheitert (Versuch $TRY von 5)." >&2
    [ "$TRY" = 5 ] || sleep $((TRY * 5))
  done
  rm -rf "${STAGE:?}"
  if [ "$DMG_OK" != 1 ]; then
    echo "Das Speicherabbild ließ sich nicht erzeugen." >&2
    exit 1
  fi
  echo "Abbild: $D"
fi
