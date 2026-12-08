#!/usr/bin/env bash
# Compile an NSIS installer from package-modern.sh's Windows staging directory.
# See README-windows-build.txt for dependencies and usage.
set -euo pipefail

version=${1:?usage: package-windows.sh VERSION ARCH PACKAGE_DIRECTORY}
architecture=${2:?usage: package-windows.sh VERSION ARCH PACKAGE_DIRECTORY}
package_dir=${3:?usage: package-windows.sh VERSION ARCH PACKAGE_DIRECTORY}
if [[ "$version" =~ ^v?([0-9]+\.[0-9]+\.[0-9]+)([-.][A-Za-z0-9.-]+)?$ ]]; then
    numeric_version=${BASH_REMATCH[1]}.0
elif [[ "$version" =~ ^ci-[0-9]+-[0-9]+$ ]]; then
    numeric_version=0.0.0.0
else
    echo "Expected a release version or a ci-RUN-ATTEMPT artifact version." >&2
    exit 1
fi
if test "$architecture" != x86_64; then
    echo "The Windows installer currently supports x86_64 only." >&2
    exit 1
fi
package_dir=$(cd "$package_dir" && pwd)
for required in wc2-modern.exe SDL2.dll liblzo2-2.dll; do
    if test ! -f "$package_dir/$required"; then
        echo "Missing Windows release file: $package_dir/$required" >&2
        exit 1
    fi
done

root=$(cd "$(dirname "$0")/.." && pwd)
compiler=${MAKENSIS:-makensis}
script="$root/packaging/windows-installer.nsi"
option_prefix=-
path_separator=/
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
        compiler=$(cygpath -u "$compiler")
        script=$(cygpath -m "$script")
        option_prefix=/
        path_separator='\'
        ;;
esac
if ! command -v "$compiler" >/dev/null; then
    echo "Install NSIS 3.13 or set MAKENSIS to the compiler executable." >&2
    exit 1
fi
dist_dir=${DIST_DIR:-"$root/dist"}
mkdir -p "$dist_dir"
dist_dir=$(cd "$dist_dir" && pwd)
installer="$dist_dir/wc2-re-${version}-windows-${architecture}-setup.exe"
if test -e "$installer"; then
    echo "Installer already exists: $installer" >&2
    exit 1
fi
work=$(mktemp -d "$dist_dir/.windows-package.XXXXXX")
cleanup() {
    rm -rf "$work"
}
trap cleanup EXIT

mkdir "$work/payload"
cp "$package_dir/wc2-modern.exe" "$package_dir/"*.dll "$work/payload/"
cp "$root/LICENSE" "$work/payload/LICENSE.txt"
cp "$root/third_party/ymfm/LICENSE" "$work/payload/YMFM-LICENSE.txt"
cp "$root/third_party/munt/COPYING.LESSER.txt" "$work/payload/MUNT-LICENSE.txt"
cp "$root/sdl2-re/third_party/stb/LICENSE" "$work/payload/STB-LICENSE.txt"
cp "$root/packaging/THIRD-PARTY-NOTICES.txt" "$work/payload/"
cp -R "$package_dir/translations" "$work/payload/"

# Generate exact install/uninstall lists from the same payload. Never remove
# arbitrary DLLs, game data, saves, or launcher preferences during uninstall.
for file in "$work/payload/"*; do
    test -f "$file" || continue
    name=$(basename "$file")
    case "$name" in
        *[!A-Za-z0-9._+-]*)
            echo "Unsupported package filename: $name" >&2
            exit 1
            ;;
    esac
    # NSIS resolves source files using its host platform's path separator.
    printf 'File "payload%s%s"\n' "$path_separator" "$name" >> "$work/install-files.nsh"
    printf 'Delete "$INSTDIR\\%s"\n' "$name" >> "$work/uninstall-files.nsh"
done
printf 'SetOutPath "$INSTDIR\\translations"\n' >> "$work/install-files.nsh"
for file in "$work/payload/translations/"*; do
    name=$(basename "$file")
    case "$name" in
        *[!A-Za-z0-9._+-]*)
            echo "Unsupported translation filename: $name" >&2
            exit 1
            ;;
    esac
    printf 'File "payload%stranslations%s%s"\n' "$path_separator" "$path_separator" "$name" >> "$work/install-files.nsh"
    printf 'Delete "$INSTDIR\\translations\\%s"\n' "$name" >> "$work/uninstall-files.nsh"
done
printf 'SetOutPath "$INSTDIR"\n' >> "$work/install-files.nsh"
printf 'RMDir "$INSTDIR\\translations"\n' >> "$work/uninstall-files.nsh"
installed_size=$(du -sk "$work/payload" | awk '{print $1}')
(
    cd "$work"
    # Native NSIS receives Windows options and paths without MSYS rewriting.
    MSYS2_ARG_CONV_EXCL='*' "$compiler" \
        "${option_prefix}NOCONFIG" "${option_prefix}NOCD" \
        "${option_prefix}WX" "${option_prefix}V3" \
        "${option_prefix}DWC2_VERSION=$version" \
        "${option_prefix}DWC2_NUMERIC_VERSION=$numeric_version" \
        "${option_prefix}DWC2_INSTALLED_SIZE=$installed_size" \
        "$script"
)
test -s "$work/installer.exe"
mv "$work/installer.exe" "$installer"
echo "Created: $installer"
