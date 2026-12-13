#!/usr/bin/env bash
set -euo pipefail

version=${1:?usage: package-modern.sh VERSION PLATFORM ARCH BINARY}
platform=${2:?usage: package-modern.sh VERSION PLATFORM ARCH BINARY}
architecture=${3:?usage: package-modern.sh VERSION PLATFORM ARCH BINARY}
binary=${4:?usage: package-modern.sh VERSION PLATFORM ARCH BINARY}

case "$version" in
    *[!A-Za-z0-9._-]*)
        echo "Invalid release version: $version" >&2
        exit 1
        ;;
esac
case "$platform" in
    linux|macos|windows) ;;
    *)
        echo "Unsupported release platform: $platform" >&2
        exit 1
        ;;
esac
case "$architecture" in
    x86_64|arm64) ;;
    *)
        echo "Unsupported release architecture: $architecture" >&2
        exit 1
        ;;
esac

test -f "$binary"
archive="wc2-re-${version}-${platform}-${architecture}-sdl2"
dist_dir=${DIST_DIR:-dist}
stage_dir="${dist_dir}/${archive}"

if test -e "$stage_dir" || test -e "${dist_dir}/${archive}.zip"; then
    echo "Release staging path already exists: $archive" >&2
    exit 1
fi

mkdir -p "$stage_dir"
cp LICENSE "$stage_dir/LICENSE.txt"
cp packaging/README-modern.txt "$stage_dir/README.txt"
cp packaging/THIRD-PARTY-NOTICES.txt \
    "$stage_dir/THIRD-PARTY-NOTICES.txt"
cp third_party/ymfm/LICENSE "$stage_dir/YMFM-LICENSE.txt"
cp third_party/munt/COPYING.LESSER.txt "$stage_dir/MUNT-LICENSE.txt"
cp sdl2-re/third_party/stb/LICENSE "$stage_dir/STB-LICENSE.txt"
# Co-op's libraries, in a build with MODERN_NET=1 as releases are.
mp=third_party/wc1-re-mp
if test -f "$mp/LICENSE"; then
    cp "$mp/LICENSE" "$stage_dir/WC1-RE-MP-LICENSE.txt"
    cp "$mp/third_party/lobbylink/LICENSE" "$stage_dir/LOBBYLINK-LICENSE.txt"
    cp packaging/JSON-LICENSE.txt "$stage_dir/JSON-LICENSE.txt"
    cp "$mp/third_party/libdatachannel/LICENSE" "$stage_dir/MPL-2.0.txt"
    cp "$mp/third_party/libdatachannel/deps/usrsctp/LICENSE.md" "$stage_dir/USRSCTP-LICENSE.txt"
    cp "$mp/third_party/libdatachannel/deps/plog/LICENSE" "$stage_dir/PLOG-LICENSE.txt"
    cp "$mp/third_party/mbedtls/LICENSE" "$stage_dir/MBEDTLS-LICENSE.txt"
    cp "$mp/third_party/utf8proc/LICENSE.md" "$stage_dir/UTF8PROC-LICENSE.txt"
    cp "$mp/third_party/nanopb/LICENSE.txt" "$stage_dir/NANOPB-LICENSE.txt"
fi
test -s "$(dirname "$binary")/translations/es.dat"
test -s "$(dirname "$binary")/translations/pl.dat"
mkdir "$stage_dir/translations"
cp "$(dirname "$binary")/translations/"*.dat "$stage_dir/translations/"
cp translations/upstream/Leeme.txt "$stage_dir/translations/Spanish-README.txt"
cp translations/upstream/CZYTAJ_MNIE.txt "$stage_dir/translations/Polish-README.txt"
cp translations/upstream/Polish-credits-and-license.txt \
    "$stage_dir/translations/Polish-LICENSE.txt"

if test "$platform" = windows; then
    executable="$stage_dir/wc2-modern.exe"
else
    executable="$stage_dir/wc2-modern"
fi
cp "$binary" "$executable"
chmod +x "$executable"

if test "$platform" = linux; then
    while read -r name marker path remainder; do
        if test "$marker" != "=>" || test ! -f "$path"; then
            continue
        fi
        case "$name" in
            libSDL2*.so*|liblzo2*.so*|libstdc++.so*|libgcc_s.so*)
                cp -L "$path" "$stage_dir/$name"
                ;;
        esac
    done < <(ldd "$binary")

    compgen -G "$stage_dir/libSDL2*.so*" >/dev/null
    compgen -G "$stage_dir/liblzo2*.so*" >/dev/null
    patchelf --force-rpath --set-rpath '$ORIGIN' "$executable"
elif test "$platform" = macos; then
    compiler=${MODERN_CXX:-c++}
    runtime_dir=$($compiler --print-runtime-dir)
    while read -r dependency; do
        name=$(basename "$dependency")
        case "$name" in
            libSDL2*.dylib|liblzo2*.dylib)
                source=$dependency
                case "$source" in
                    @rpath/*) source="$runtime_dir/$name" ;;
                esac
                test -f "$source"
                cp -L "$source" "$stage_dir/$name"
                install_name_tool -change "$dependency" \
                    "@executable_path/$name" "$executable"
                install_name_tool -id "@executable_path/$name" \
                    "$stage_dir/$name"
                codesign --force --sign - "$stage_dir/$name"
                ;;
        esac
    done < <(otool -L "$binary" | tail -n +2 | awk '{print $1}')

    compgen -G "$stage_dir/libSDL2*.dylib" >/dev/null
    compgen -G "$stage_dir/liblzo2*.dylib" >/dev/null
    codesign --force --sign - "$executable"
else
    : "${MINGW_PREFIX:?MINGW_PREFIX is required for Windows packaging}"
    while IFS= read -r dependency; do
        test -n "$dependency" || continue
        dependency=$(cygpath -u "$dependency")
        case "$dependency" in
            "$MINGW_PREFIX"/bin/*.dll)
                cp -L "$dependency" "$stage_dir/$(basename "$dependency")"
                ;;
        esac
    done < <(
        ntldd -R "$binary" |
            awk '/=>/ { sub(/^.*=> /, ""); sub(/ \(0x.*$/, ""); print }'
    )

    # The loop above copies every MSYS2 DLL the executable loads. Rust 1.100
    # stopped linking the static Slint library to libunwind, so libunwind.dll
    # is no longer one of them.
    for required in SDL2.dll liblzo2-2.dll; do
        if test ! -f "$stage_dir/$required"; then
            echo "Windows release is missing $required" >&2
            exit 1
        fi
    done
fi

sdl2-re/packaging/verify-sdl2.sh "$stage_dir"

(
    cd "$stage_dir"
    zip -9 -r "../${archive}.zip" .
)
test -s "${dist_dir}/${archive}.zip"
