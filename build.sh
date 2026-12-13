#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Build, test and package kwin-touchpad-filter for the KWin installed on this
# machine. See README.md for the full workflow.
#
#   ./build.sh            check dependencies, build, run tests, write dist/*.deb
#   ./build.sh --install  all of the above, then install the .deb (uses sudo)
#   ./build.sh --upgrade  remove the plugin package, run a full system upgrade,
#                         then build, test, package and install (uses sudo)
#   ./build.sh --status   show the installed plugin, KWin versions, whether the
#                         effect is loaded, and whether a KWin update is waiting

set -euo pipefail

readonly PKG=kwin-touchpad-filter
readonly PLUGIN_ID=kwin_touchpad_filter
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly SCRIPT_DIR
readonly BUILD_DIR="$SCRIPT_DIR/build"
readonly STAGE_DIR="$BUILD_DIR/stage"
readonly DIST_DIR="$SCRIPT_DIR/dist"

# These come from one source package and must be at the same version: the
# library the plugin links against, the compositor that loads it, and the
# headers it is built with.
readonly KWIN_PKGS=(libkwin6 kwin-wayland kwin-dev)

# kwin-dev pulls in most of what's needed. libwayland-dev and libdrm-dev are
# listed because KWin's CMake config looks them up (find_dependency in
# KWinConfig.cmake) but kwin-dev doesn't depend on them.
readonly BUILD_DEPS=(
    cmake g++ pkgconf extra-cmake-modules dpkg-dev
    kwin-dev qt6-base-dev libkf6coreaddons-dev libwayland-dev libdrm-dev
)

# Set by read_kwin_versions.
KWIN_PKG_VERSION=""      # e.g. 4:6.6.7-0ubuntu1
KWIN_UPSTREAM_VERSION="" # e.g. 6.6.7
# Set by do_package.
DEB_PATH=""
DEB_VERSION=""

log() { printf '\n==> %s\n' "$*"; }
warn() { printf 'warning: %s\n' "$*" >&2; }
die() {
    printf '\nerror: %s\n' "$*" >&2
    exit 1
}

pkg_version() { dpkg-query -W -f='${Version}' "$1" 2>/dev/null || true; }

is_installed() {
    [[ "$(dpkg-query -W -f='${db:Status-Status}' "$1" 2>/dev/null || true)" == installed ]]
}

# 4:6.6.7-0ubuntu1 -> 6.6.7
upstream_version() {
    local v=${1#*:}
    printf '%s' "${v%-*}"
}

check_build_deps() {
    local missing=() p
    for p in "${BUILD_DEPS[@]}"; do
        is_installed "$p" || missing+=("$p")
    done
    if ((${#missing[@]})); then
        die "missing build dependencies. Install them with:
    sudo apt install ${missing[*]}"
    fi
}

read_kwin_versions() {
    local ref p v
    ref=$(pkg_version libkwin6)
    [[ -n $ref ]] || die "libkwin6 is not installed. Is this a Plasma Wayland system?"
    for p in "${KWIN_PKGS[@]}"; do
        v=$(pkg_version "$p")
        [[ $v == "$ref" ]] || die "KWin packages are at different versions ($p: ${v:-not installed}, libkwin6: $ref).
Finish the upgrade first (sudo apt full-upgrade), then run this again."
    done
    KWIN_PKG_VERSION=$ref
    KWIN_UPSTREAM_VERSION=$(upstream_version "$ref")
}

warn_if_running_kwin_differs() {
    local running
    running=$(kwin_wayland --version 2>/dev/null | awk '{print $2}' || true)
    if [[ -n $running && $running != "$KWIN_UPSTREAM_VERSION" ]]; then
        warn "the running KWin is $running but the installed one is $KWIN_UPSTREAM_VERSION.
         Log out and back in after installing so the new KWin and plugin load together."
    fi
}

project_version() {
    sed -nE 's/^project\(kwin_touchpad_filter VERSION ([0-9.]+).*/\1/p' "$SCRIPT_DIR/CMakeLists.txt"
}

do_build() {
    log "Building against KWin $KWIN_UPSTREAM_VERSION (package $KWIN_PKG_VERSION)"
    rm -rf "$BUILD_DIR"
    cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr \
        -DEXPECTED_KWIN_VERSION="$KWIN_UPSTREAM_VERSION"
    cmake --build "$BUILD_DIR" -j"$(nproc)"

    log "Running unit tests"
    ctest --test-dir "$BUILD_DIR" --output-on-failure --no-tests=error
}

do_package() {
    log "Packaging"
    rm -rf "$STAGE_DIR"
    DESTDIR="$STAGE_DIR" cmake --install "$BUILD_DIR" >/dev/null

    # The package must contain exactly one file: the plugin, in the directory
    # KWin searches (<Qt plugin dir>/kwin/effects/plugins).
    local multiarch rel so staged
    multiarch=$(dpkg-architecture -qDEB_HOST_MULTIARCH)
    rel="usr/lib/$multiarch/qt6/plugins/kwin/effects/plugins/$PLUGIN_ID.so"
    so="$STAGE_DIR/$rel"
    staged=$(cd "$STAGE_DIR" && find . -type f | sort)
    [[ -f $so ]] || die "plugin was not installed to /$rel. Staged files:
$staged"
    [[ $staged == "./$rel" ]] || die "unexpected files staged besides the plugin:
$staged"

    # KWin refuses to load a plugin whose metadata names a different KWin
    # version (effectloader.cpp). Make sure ours names the installed one.
    LC_ALL=C grep -aqF "org.kde.kwin.EffectPluginFactory$KWIN_UPSTREAM_VERSION" "$so" ||
        die "plugin metadata does not carry KWin version $KWIN_UPSTREAM_VERSION; KWin would refuse to load it."

    local arch kv size
    arch=$(dpkg --print-architecture)
    kv=${KWIN_PKG_VERSION#*:}
    DEB_VERSION="$(project_version)+kwin${kv//-/.}"
    size=$(du -sk "$STAGE_DIR/usr" | cut -f1)

    mkdir -p "$STAGE_DIR/DEBIAN"
    chmod 0755 "$STAGE_DIR/DEBIAN"
    cat >"$STAGE_DIR/DEBIAN/control" <<EOF
Package: $PKG
Version: $DEB_VERSION
Architecture: $arch
Maintainer: kwin-touchpad-filter local build <nobody@localhost>
Installed-Size: $size
Depends: libkwin6 (= $KWIN_PKG_VERSION), kwin-wayland (= $KWIN_PKG_VERSION)
Section: kde
Priority: optional
Description: KWin effect that swallows touchpad swipes with 3+ fingers
 Local build against KWin $KWIN_UPSTREAM_VERSION (package $KWIN_PKG_VERSION).
 Stops KWin's built-in 3- and 4-finger touchpad gestures so tools such as
 libinput-gestures can handle them instead.
 .
 Pinned to this exact KWin package version, so apt holds back KWin updates
 until the plugin is rebuilt with ./build.sh --upgrade.
EOF

    mkdir -p "$DIST_DIR"
    DEB_PATH="$DIST_DIR/${PKG}_${DEB_VERSION}_${arch}.deb"
    dpkg-deb --root-owner-group --build "$STAGE_DIR" "$DEB_PATH" >/dev/null
    log "Package: $DEB_PATH"
}

do_install() {
    log "Installing $PKG $DEB_VERSION (apt will ask for confirmation)"
    if is_installed "$PKG" && [[ $(pkg_version "$PKG") == "$DEB_VERSION" ]]; then
        sudo apt install --reinstall "$DEB_PATH"
    else
        sudo apt install "$DEB_PATH"
    fi
    [[ $(pkg_version "$PKG") == "$DEB_VERSION" ]] || die "$PKG $DEB_VERSION does not appear to be installed."

    cat <<EOF

Installed. Log out and back in to load it. Then check with:
    ./build.sh --status
    journalctl --user -b | grep $PLUGIN_ID
EOF
}

do_upgrade() {
    if is_installed "$PKG"; then
        log "Removing $PKG so apt can upgrade KWin"
        echo "If you cancel the upgrade, run ./build.sh --install to put the plugin back."
        sudo apt remove "$PKG"
    fi
    log "Upgrading the system"
    sudo apt update
    sudo apt full-upgrade
}

do_status() {
    local kv running pending enabled loaded
    kv=$(pkg_version libkwin6)
    running=$(kwin_wayland --version 2>/dev/null | awk '{print $2}' || true)
    echo "Installed KWin (libkwin6): ${kv:-not installed}"
    echo "Running KWin:              ${running:-unknown}"

    if is_installed "$PKG"; then
        echo "$PKG:      $(pkg_version "$PKG")"
        echo "  pinned to:               $(dpkg-query -W -f='${Depends}' "$PKG")"
    else
        echo "$PKG:      not installed"
    fi

    enabled=$(kreadconfig6 --file kwinrc --group Plugins --key "${PLUGIN_ID}Enabled" 2>/dev/null || true)
    echo "Enabled in kwinrc:         ${enabled:-default (true)}"

    loaded=$(busctl --user call org.kde.KWin /Effects org.kde.kwin.Effects \
        isEffectLoaded s "$PLUGIN_ID" 2>/dev/null | awk '{print $2}' || true)
    echo "Loaded in running KWin:    ${loaded:-unknown (no Plasma session?)}"

    pending=$(apt list --upgradable 2>/dev/null | grep -E '^(libkwin6|kwin-wayland|kwin-dev)/' || true)
    if [[ -n $pending ]]; then
        echo
        echo "A KWin update is waiting (held back by the pin). Rebuild with:"
        echo "    ./build.sh --upgrade"
    fi
    echo
    echo "(Pending updates are as of the last 'apt update'.)"
}

usage() {
    sed -n '4,12p' "$0" | sed 's/^# \{0,1\}//'
    exit "${1:-0}"
}

main() {
    local mode=build
    case "${1:-}" in
    "") ;;
    --install) mode=install ;;
    --upgrade) mode=upgrade ;;
    --status) mode=status ;;
    -h | --help) usage 0 ;;
    *) usage 1 ;;
    esac
    (($# <= 1)) || usage 1

    if [[ $mode == status ]]; then
        do_status
        return
    fi

    [[ $EUID -ne 0 ]] || die "run as your normal user; the script calls sudo where needed."

    if [[ $mode == upgrade ]]; then
        do_upgrade
    fi

    check_build_deps
    read_kwin_versions
    warn_if_running_kwin_differs
    do_build
    do_package

    if [[ $mode == install || $mode == upgrade ]]; then
        do_install
    else
        echo
        echo "Not installed. Run ./build.sh --install to install it."
    fi
}

main "$@"
