#!/usr/bin/env python3
"""collect client packages and checksums for a release."""

import argparse
import hashlib
from pathlib import Path
import re
import shutil


PACKAGES = (
    ("chromeos-x64", "deb"),
    ("chromeos-arm64", "deb"),
    ("freebsd-x64", "tar.gz"),
    ("openbsd-x64", "tar.gz"),
    ("linux-x64", "tar.gz"),
    ("ubuntu-22.04-x64", "deb"),
    ("ubuntu-24.04-x64", "deb"),
    ("ubuntu-26.04-x64", "deb"),
    ("debian-12-x64", "deb"),
    ("debian-13-x64", "deb"),
    ("fedora-44-x64", "rpm"),
    ("fedora-45-x64", "rpm"),
    ("arch-x64", "pkg.tar.zst"),
    ("linux-x64", "AppImage"),
    ("windows-x64", "zip"),
    ("windows-x64", "exe"),
    ("windows-x86", "zip"),
    ("windows-x86", "exe"),
    ("macos-arm64", "zip"),
    ("macos-x64", "zip"),
)


def prepare(tag, artifacts, output):
    if not re.fullmatch(r"v(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)", tag) or len(tag) > 40:
        raise ValueError("release tags must use v0.0.0")
    sources = []
    for platform, extension in PACKAGES:
        matches = list((artifacts / f"prisontest-{platform}").glob(f"*.{extension}"))
        if len(matches) != 1 or matches[0].is_symlink() or not matches[0].is_file() or matches[0].stat().st_size == 0:
            raise ValueError(f"expected one complete {platform} .{extension} package")
        sources.append((matches[0], f"prisontest-{tag}-{platform}.{extension}"))
    assets = output / "assets"
    assets.mkdir(parents=True, exist_ok=True)
    if any(assets.iterdir()):
        raise ValueError("release staging directory must be empty")
    checksums = []
    for source, name in sources:
        target = assets / name
        shutil.copyfile(source, target)
        digest = hashlib.sha256()
        with target.open("rb") as package:
            for chunk in iter(lambda: package.read(1048576), b""):
                digest.update(chunk)
        checksums.append(f"{digest.hexdigest()}  {name}")
    (assets / "SHA256SUMS.txt").write_text("\n".join(checksums) + "\n", encoding="utf-8")
    (output / "notes.md").write_text(f"""prisontest {tag}

- windows: choose x64 or x86 (win32) and run the .exe installer. for a portable copy, extract the zip and run `prisontest.cmd`.
- linux: run the AppImage, choose the package matching your distribution and version, or extract the tar.gz and run `usr/bin/prisontest`.
- arch linux x64: install with `sudo pacman -U ./prisontest-{tag}-arch-x64.pkg.tar.zst`.
- chromeos: enable the linux development environment, then install the x64 or arm64 .deb for your device.
- freebsd 15.2 amd64: install dependencies with `sudo pkg install sdl2 libglvnd freetype2 png jsoncpp curl`, extract the archive and run `./bin/prisontest`.
- openbsd 8.0 amd64: install dependencies with `doas pkg_add sdl2 png jsoncpp curl`, extract the archive and run `./bin/prisontest`.
- macos: extract the zip and open `prisontest.app`. choose apple silicon or intel for your mac.

the linux tar.gz needs SDL2, OpenGL, FreeType, libpng and libcurl from your
package manager. for example, install the deb with `sudo apt install ./prisontest-{tag}-ubuntu-26.04-x64.deb`,
or the rpm with `sudo dnf install ./prisontest-{tag}-fedora-45-x64.rpm`.
for the AppImage, run `chmod +x prisontest-{tag}-linux-x64.AppImage` first.
JsonCpp is bundled in all linux packages. macos builds are ad-hoc signed and not notarized; windows builds
are not signed.

all game assets are included. the first launch works offline without an asset download or cache.
existing worlds remain in the normal per-user save directory.

SHA256SUMS.txt contains checksums for all {len(sources)} packages. use the named client
packages above; github's automatic source archives are not playable builds.
""", encoding="utf-8")
    print(f"release: staged {len(sources)} packages and checksums in {assets}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tag")
    parser.add_argument("artifacts", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        prepare(args.tag, args.artifacts, args.output)
    except (OSError, ValueError) as error:
        parser.exit(1, f"release: {error}\n")
