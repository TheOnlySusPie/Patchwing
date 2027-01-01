#!/usr/bin/env bash
set -euo pipefail

# Build a reproducible x86_64 AppImage for Patchwing.
# Usage:
#   ./packaging/build-appimage.sh
# Optional env vars:
#   BUNDLE_ALPM=1   (default: 1 — bundle libalpm.so; set 0 to rely on host libalpm)
#   VERSION=0.1.0   (default: parsed from CMakeLists.txt)

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build-appimage"
APPDIR="${BUILD_DIR}/AppDir"
DIST_DIR="${ROOT_DIR}/dist"
BUNDLE_ALPM="${BUNDLE_ALPM:-1}"

VERSION="${VERSION:-$(sed -n 's/^[[:space:]]*VERSION[[:space:]]*\([0-9][0-9.]*\).*/\1/p' "${ROOT_DIR}/CMakeLists.txt" | head -n 1)}"
VERSION="${VERSION:-0.1.0}"

require_tool() {
    local tool="$1"
    local hint="$2"
    if ! command -v "${tool}" >/dev/null 2>&1; then
        echo "ERROR: Missing required tool '${tool}'." >&2
        echo "       ${hint}" >&2
        exit 1
    fi
}

require_tool cmake "Install with: sudo pacman -S --needed cmake"
require_tool ninja "Install with: sudo pacman -S --needed ninja"
require_tool patchelf "Install with: sudo pacman -S --needed patchelf"

# Accept either system-installed names or official AppImage filenames.
LINUXDEPLOY="$(command -v linuxdeploy || command -v linuxdeploy-x86_64.AppImage || true)"
LINUXDEPLOY_QT="$(command -v linuxdeploy-plugin-qt || command -v linuxdeploy-plugin-qt-x86_64.AppImage || true)"

if [[ -z "${LINUXDEPLOY}" || -z "${LINUXDEPLOY_QT}" ]]; then
    echo "ERROR: linuxdeploy and linuxdeploy-plugin-qt are required to pack the AppImage." >&2
    echo "       Download the official continuous releases into ~/.local/bin:" >&2
    echo "         mkdir -p ~/.local/bin" >&2
    echo "         curl -fL -o ~/.local/bin/linuxdeploy https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage" >&2
    echo "         curl -fL -o ~/.local/bin/linuxdeploy-plugin-qt https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage" >&2
    echo "         chmod +x ~/.local/bin/linuxdeploy ~/.local/bin/linuxdeploy-plugin-qt" >&2
    exit 1
fi

echo "==> Building Patchwing v${VERSION} (Release)..."
rm -rf "${APPDIR}"
mkdir -p "${BUILD_DIR}" "${DIST_DIR}"

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "${BUILD_DIR}"
DESTDIR="${APPDIR}" cmake --install "${BUILD_DIR}"

# Validate desktop & AppStream metadata if validators are installed.
if command -v desktop-file-validate >/dev/null 2>&1; then
    desktop-file-validate "${APPDIR}/usr/share/applications/org.patchwing.updater.desktop"
fi
if command -v appstreamcli >/dev/null 2>&1; then
    appstreamcli validate --no-net "${APPDIR}/usr/share/metainfo/org.patchwing.updater.appdata.xml"
fi

# Ensure linuxdeploy-plugin-qt uses Qt 6 (not Qt 5 /usr/bin/qmake on Arch/CachyOS).
QMAKE_BIN="$(command -v qmake6 || true)"
if [[ -z "${QMAKE_BIN}" && -x /usr/lib/qt6/bin/qmake ]]; then
    QMAKE_BIN="/usr/lib/qt6/bin/qmake"
fi
if [[ -z "${QMAKE_BIN}" ]]; then
    echo "ERROR: qmake6 not found. Install qt6-base." >&2
    exit 1
fi

# Build a filtered Qt plugins view (without optional KDE kimageformats kimg_*.so
# plugins like kimg_jxr.so which require uninstalled optional deps such as
# libjxrglue.so.0 and add tens of MB Patchwing doesn't need).
FILTERED_PLUGINS="${BUILD_DIR}/qt-plugins-filtered"
rm -rf "${FILTERED_PLUGINS}"
mkdir -p "${FILTERED_PLUGINS}/imageformats"
REAL_PLUGINS="$("${QMAKE_BIN}" -query QT_INSTALL_PLUGINS)"
for entry in "${REAL_PLUGINS}"/*; do
    base="$(basename "${entry}")"
    if [[ "${base}" == "imageformats" ]]; then
        for imgp in "${entry}"/libq*.so; do
            [[ -e "${imgp}" ]] && ln -s "${imgp}" "${FILTERED_PLUGINS}/imageformats/$(basename "${imgp}")"
        done
    else
        ln -s "${entry}" "${FILTERED_PLUGINS}/${base}"
    fi
done

QMAKE_WRAP="${BUILD_DIR}/qmake6-appimage"
cat > "${QMAKE_WRAP}" <<EOF
#!/usr/bin/env bash
if [[ "\${1:-}" == "-query" && "\${2:-}" == "QT_INSTALL_PLUGINS" ]]; then
    printf '%s\n' '${FILTERED_PLUGINS}'
    exit 0
fi
"${QMAKE_BIN}" "\$@" | sed "s|QT_INSTALL_PLUGINS:${REAL_PLUGINS}|QT_INSTALL_PLUGINS:${FILTERED_PLUGINS}|g"
EOF
chmod +x "${QMAKE_WRAP}"

export QMAKE="${QMAKE_WRAP}"
export QML_SOURCES_PATHS="${ROOT_DIR}/qml"
# Arch/CachyOS GCC binaries use .relr.dyn sections which break linuxdeploy's bundled strip.
export NO_STRIP="${NO_STRIP:-1}"
export LINUXDEPLOY_OUTPUT_VERSION="${VERSION}"
export LDAI_OUTPUT="${DIST_DIR}/Patchwing-${VERSION}-x86_64.AppImage"
# Metadata is already validated with --no-net above; skip online URL fetch in appimagetool
# (important for offline builds or while the GitHub repo is still private).
export LDAI_NO_APPSTREAM="${LDAI_NO_APPSTREAM:-1}"

EXTRA_ARGS=()
if [[ "${BUNDLE_ALPM}" == "0" ]]; then
    echo "==> Excluding libalpm from bundle (will use host libalpm.so)..."
    EXTRA_ARGS+=(--exclude-library "libalpm.so*")
fi

echo "==> Deploying Qt 6 / QML / KF6 runtime (QMAKE=${QMAKE_BIN}, NO_STRIP=${NO_STRIP})..."
export PATH="$(dirname "${LINUXDEPLOY_QT}"):/usr/lib/qt6:/usr/lib/qt6/bin:${PATH}"
"${LINUXDEPLOY}" \
    --appdir "${APPDIR}" \
    --executable "${APPDIR}/usr/bin/patchwing" \
    --desktop-file "${APPDIR}/usr/share/applications/org.patchwing.updater.desktop" \
    --icon-file "${APPDIR}/usr/share/icons/hicolor/256x256/apps/org.patchwing.updater.png" \
    --custom-apprun "${ROOT_DIR}/packaging/AppRun" \
    --plugin qt \
    "${EXTRA_ARGS[@]}"

# Ensure top-level 256x256 PNG icon and .DirIcon exist so appimagetool never warns.
install -m 0644 "${ROOT_DIR}/packaging/org.patchwing.updater.png" "${APPDIR}/org.patchwing.updater.png"
ln -sf "org.patchwing.updater.png" "${APPDIR}/.DirIcon"

echo "==> Packing AppImage (LDAI_NO_APPSTREAM=${LDAI_NO_APPSTREAM})..."
"${LINUXDEPLOY}" \
    --appdir "${APPDIR}" \
    --custom-apprun "${ROOT_DIR}/packaging/AppRun" \
    --output appimage

echo "==> Done! AppImage output: ${LDAI_OUTPUT}"
