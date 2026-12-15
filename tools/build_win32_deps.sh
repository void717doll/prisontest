#!/bin/sh
set -eu

if [ "${MSYSTEM:-}" != MINGW32 ] || [ "$(gcc -dumpmachine)" != i686-w64-mingw32 ]; then
    echo 'run this script in an msys2 mingw32 shell with the i686 compiler' >&2
    exit 1
fi

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build_dir="$project_dir/build/win32-deps"
install_prefix=$(cygpath -m "$MINGW_PREFIX")
export CMAKE_GENERATOR=Ninja
. "$project_dir/tools/build_native_deps.sh"

# MSYS curl downloads the archives. The game needs a native 32-bit libcurl.
build_library curl-8.24.0 \
    https://curl.se/download/curl-8.24.0.tar.xz \
    fc2186817a3966cc99567da5d7284bcd5ed0538d654a634f666ebeeeebe4b174 \
    -DCURL_USE_SCHANNEL=ON -DCURL_USE_OPENSSL=OFF -DCURL_USE_LIBPSL=OFF \
    -DBUILD_CURL_EXE=OFF -DBUILD_TESTING=OFF -DBUILD_EXAMPLES=OFF \
    -DBUILD_LIBCURL_DOCS=OFF -DBUILD_MISC_DOCS=OFF

install -Dm644 "$build_dir/curl-8.24.0/COPYING" "$MINGW_PREFIX/share/licenses/curl/COPYING"
install -Dm644 "$build_dir/SDL2-2.32.10/LICENSE.txt" "$MINGW_PREFIX/share/licenses/SDL2/LICENSE"
install -Dm644 "$build_dir/libpng-1.6.59/LICENSE" "$MINGW_PREFIX/share/licenses/libpng/LICENSE"
install -Dm644 "$build_dir/freetype-2.15.0/docs/FTL.TXT" "$MINGW_PREFIX/share/licenses/freetype/FTL.TXT"
install -Dm644 "$build_dir/jsoncpp-1.9.6/LICENSE" "$MINGW_PREFIX/share/licenses/jsoncpp/LICENSE"
pkg-config --modversion sdl2 freetype2 libpng jsoncpp libcurl
