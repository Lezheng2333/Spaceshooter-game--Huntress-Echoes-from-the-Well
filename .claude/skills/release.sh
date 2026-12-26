#!/bin/bash
# === Huntress: Echoes from the Well — Release Script ===
# Usage: .claude/skills/release.sh <version> <title>
# Example: .claude/skills/release.sh 1.2.9 "Ver 1.2.9: description"
#
# Prerequisites (already done by Claude before running this):
#   1. DEVELOPMENT_LOG.md updated with new version entry
#   2. README.md updated (download links, What's New, project structure)
#   3. Source code version string updated
#   4. Code compiles cleanly
# This script handles: compile → package .app (+ icon) → sign → zip → git commit/push → gh release

set -e

VERSION="$1"
TITLE="$2"
NOTES="$3"

if [ -z "$VERSION" ] || [ -z "$TITLE" ]; then
    echo "Usage: release.sh <version> <title> [notes]"
    echo "Example: release.sh 1.2.9 'Ver 1.2.9: new features'"
    exit 1
fi

PROJECT_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SRC_DIR="$PROJECT_ROOT/v2.0.0"
RELEASE_DIR="$SRC_DIR/Release Version"
GAME_NAME="Huntress: Echoes from the Well"
SAVE_DIR_NAME="${GAME_NAME} save files"
GITHUB_REPO="Spaceshooter-game--Huntress-Echoes-from-the-Well"
APP_NAME="${GAME_NAME} ver${VERSION}.app"
ZIP_NAME="${GAME_NAME} ver${VERSION}.zip"
SRC_FILE="main.cpp"
SRC_SUBDIR="multiple code files"
ICON_SRC="$PROJECT_ROOT/art/icon/huntress/Huntress.icns"
ICON_NAME="Huntress"

# 从已跟踪的稳定归档提取真正的 SDL2，避免 Homebrew sdl2-compat 引入 SDL3/新系统依赖。
SDL_TEMP=$(mktemp -d)
trap 'rm -rf "$SDL_TEMP"' EXIT
SDL_LIB="$SDL_TEMP/libSDL2-2.0.0.dylib"
RELEASE_BIN="$SDL_TEMP/huntress"
unzip -p "$PROJECT_ROOT/v1.0.0/Shooter ver1.0.0.zip" \
    'Shooter ver1.0.0.app/Contents/Frameworks/libSDL2-2.0.0.dylib' > "$SDL_LIB"
echo "=== Step 1: Compile ==="
cd "$SRC_DIR/$SRC_SUBDIR"
clang++ -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -D_THREAD_SAFE -mmacosx-version-min=11.0 "$SRC_FILE" -o "$RELEASE_BIN" \
    "$SDL_LIB"
echo "Compile OK"

if [ ! -f "$ICON_SRC" ]; then
    echo "ERROR: App icon not found: $ICON_SRC"
    exit 1
fi


echo "=== Step 2: Package .app ==="
APP_DIR="$RELEASE_DIR/$APP_NAME"
rm -rf "$APP_DIR"
mkdir -p "$APP_DIR/Contents/MacOS"
mkdir -p "$APP_DIR/Contents/Frameworks"
mkdir -p "$APP_DIR/Contents/Resources"

cp "$RELEASE_BIN" "$APP_DIR/Contents/MacOS/huntress"
# Finder 启动时 cwd 不固定：启动器进入 Resources，语音相对路径保持有效。
# 分发版存档固定放在 .app 同级目录的 "Huntress: Echoes from the Well save files" 中，
# 便于随 app 一起移动；若 app 所在目录不可写（例如安装到 /Applications），才回退到
# Application Support。
cat > "$APP_DIR/Contents/MacOS/launch" <<'LAUNCH'
#!/bin/bash
set -e
if [ -z "${HUNTRESS_SAVE_DIR:-}" ]; then
    APP_PARENT="$(cd "$(dirname "$0")/../../.." && pwd)"
    CANDIDATE_SAVE_DIR="$APP_PARENT/@SAVE_DIR_NAME@"
    if mkdir -p "$CANDIDATE_SAVE_DIR" && [ -w "$CANDIDATE_SAVE_DIR" ]; then
        export HUNTRESS_SAVE_DIR="$CANDIDATE_SAVE_DIR"
    else
        export HUNTRESS_SAVE_DIR="$HOME/Library/Application Support/HuntressEchoesFromTheWell/saves"
    fi
fi
mkdir -p "$HUNTRESS_SAVE_DIR"
cd "$(dirname "$0")/../Resources"
exec ../MacOS/huntress "$@"
LAUNCH
sed -i '' "s|@SAVE_DIR_NAME@|${SAVE_DIR_NAME}|g" "$APP_DIR/Contents/MacOS/launch"
chmod +x "$APP_DIR/Contents/MacOS/launch"
if [ -d voice ]; then
    cp -R voice "$APP_DIR/Contents/Resources/voice"
fi
# App icon: 图标源文件在 art/icon/huntress/，随 app 一起分发。
cp "$ICON_SRC" "$APP_DIR/Contents/Resources/${ICON_NAME}.icns"
echo "App icon: ${ICON_NAME}.icns"
cp "$SDL_LIB" "$APP_DIR/Contents/Frameworks/"
install_name_tool -id @executable_path/../Frameworks/libSDL2-2.0.0.dylib \
    "$APP_DIR/Contents/Frameworks/libSDL2-2.0.0.dylib"

cat > "$APP_DIR/Contents/Info.plist" << PLEOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleExecutable</key>
    <string>launch</string>
    <key>CFBundleIdentifier</key>
    <string>com.lezheng2333.huntress-echoes-from-the-well</string>
    <key>CFBundleName</key>
    <string>${GAME_NAME}</string>
    <key>CFBundleDisplayName</key>
    <string>${GAME_NAME}</string>
    <key>CFBundleVersion</key>
    <string>${VERSION}</string>
    <key>CFBundleShortVersionString</key>
    <string>${VERSION}</string>
    <key>CFBundleIconFile</key>
    <string>${ICON_NAME}</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>LSMinimumSystemVersion</key>
    <string>11.0</string>
    <key>NSHighResolutionCapable</key>
    <true/>
</dict>
</plist>
PLEOF

echo "=== Step 3: Verify icon & Code Sign ==="
if [ ! -f "$APP_DIR/Contents/Resources/${ICON_NAME}.icns" ]; then
    echo "ERROR: icon missing in app bundle"
    exit 1
fi
/usr/libexec/PlistBuddy -c "Print :CFBundleIconFile" "$APP_DIR/Contents/Info.plist" | grep -qx "$ICON_NAME" \
    || { echo "ERROR: CFBundleIconFile mismatch"; exit 1; }
file "$APP_DIR/Contents/Resources/${ICON_NAME}.icns" | grep -q "Mac OS X icon" \
    || { echo "ERROR: invalid .icns"; exit 1; }
echo "Icon verify OK"
codesign --force --deep --sign - "$APP_DIR"
echo "Sign OK"

echo "=== Step 4: Create .zip ==="
cd "$RELEASE_DIR"
ditto -c -k --keepParent "$APP_NAME" "$ZIP_NAME"
ls -la "$ZIP_NAME"
echo "Zip OK"

# GitHub Release uses the dotted asset name used by previous releases
# (the local artifact keeps the readable app name with spaces/colon).
ASSET_NAME="Huntress.Echoes.from.the.Well.ver${VERSION}.zip"
cp "$ZIP_NAME" "$ASSET_NAME"
echo "Release asset copy: $ASSET_NAME"

# 允许先打包并验证，再执行提交/推送/发布。
if [ "${4:-}" = "--package-only" ]; then exit 0; fi

echo "=== Step 5: Git commit & push ==="
cd "$PROJECT_ROOT"
# 发布包（.app/.zip）不入库：zip 由 Step 6 的 gh release 作为 Release 附件上传
git add -A
# .claude/ 在 .gitignore 里（IDE 目录），但本脚本本身是已跟踪文件，需 -f 强制暂存
git add -f .claude/skills/release.sh
git commit -m "$TITLE"
git push origin main
echo "Push OK"

echo "=== Step 6: GitHub Release ==="
if [ -n "$NOTES" ]; then
    if [ -f "$NOTES" ]; then
        gh release create "v${VERSION}" --title "$TITLE" --notes-file "$NOTES" "$RELEASE_DIR/$ASSET_NAME" --target "$(git rev-parse HEAD)"
    else
        gh release create "v${VERSION}" --title "$TITLE" --notes "$NOTES" "$RELEASE_DIR/$ASSET_NAME" --target "$(git rev-parse HEAD)"
    fi
else
    gh release create "v${VERSION}" --title "$TITLE" "$RELEASE_DIR/$ASSET_NAME"
fi
echo "=== Release v${VERSION} complete! ==="
echo "URL: https://github.com/Lezheng2333/${GITHUB_REPO}/releases/tag/v${VERSION}"
