#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build_dir="$project_dir/build/mac-deps"
install_prefix="$build_dir/prefix"
export CMAKE_PREFIX_PATH="$install_prefix"
export PKG_CONFIG_LIBDIR="$install_prefix/lib/pkgconfig"
export PKG_CONFIG_PATH="$PKG_CONFIG_LIBDIR"
export CMAKE_BUILD_PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-3}"
export CMAKE_GENERATOR="Unix Makefiles"
export CMAKE_OSX_ARCHITECTURES=x86_64
cmake --version
pkg-config --version
. "$project_dir/tools/build_native_deps.sh"
# The macOS SDK supplies libcurl but no pkg-config file.
cat > "$PKG_CONFIG_LIBDIR/libcurl.pc" <<EOF
Name: libcurl
Description: macOS system libcurl
Version: $(/usr/bin/curl-config --version | awk '{print $2}')
Libs: $(/usr/bin/curl-config --libs)
EOF
mkdir -p "$install_prefix/etc/ssl/certs" "$install_prefix/share/licenses/prisontest"
cp /etc/ssl/cert.pem "$install_prefix/etc/ssl/certs/ca-bundle.crt"
licenses="$install_prefix/share/licenses/prisontest"
cp "$build_dir/SDL2-2.32.10/LICENSE.txt" "$licenses/SDL2-LICENSE.txt"
cp "$build_dir/libpng-1.6.59/LICENSE" "$licenses/libpng-LICENSE"
cp "$build_dir/freetype-2.15.0/docs/FTL.TXT" "$licenses/freetype-FTL.TXT"
pkg-config --modversion sdl2 freetype2 libpng jsoncpp libcurl
