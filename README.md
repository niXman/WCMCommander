# WCM Commander

[![linux-gcc](https://github.com/niXman/wcm/actions/workflows/linux-gcc.yml/badge.svg)](https://github.com/niXman/wcm/actions/workflows/linux-gcc.yml)
[![windows-mingw-w64](https://github.com/niXman/wcm/actions/workflows/windows-mingw-w64.yml/badge.svg)](https://github.com/niXman/wcm/actions/workflows/windows-mingw-w64.yml)

Multi-platform open-source file manager (Windows, Linux, FreeBSD, OS X)
with Far Manager look-and-feel.

This repository is a maintained fork of
[corporateshark/WCMCommander](https://github.com/corporateshark/WCMCommander),
itself based on Wal Commander by Valery Goryachev
([wal-commander.org](http://www.wal-commander.org)).

**Repository:** https://github.com/niXman/wcm

## Status

Active maintenance lives here (`niXman/wcm`). Upstream
`corporateshark/WCMCommander` and the old `wcm.linderdaum.com` site/downloads
are historical references only.

Current focus:

- assorted fixes and improvements on top of 0.20.0
- a **Carbide-x64** Windows package
- continued development after that packaging lands

## Maintainer

Maintained by **niXman** ([GitHub](https://github.com/niXman)).

Original WCM Commander work by Sergey Kosarevsky and contributors
(see `Contributors.txt`). License remains MIT.

## Features

- Far Manager-like panels, editor shortcuts, and overall UX
- built-in terminal
- built-in text editor with syntax highlighting
- built-in text viewer
- virtual file systems: FTP, SFTP (libssh2), SMB (Unix), archives (libarchive)
- optional shared plugins (`.so` / `.dll`) or built-in plugins when linking
  dependencies statically (`WCM_DEP_VARIANT=static`)

## Screenshots

![Panels](docs/wcm-panels.jpg)

![Editor](docs/wcm-editor.jpg)

## Build

Requirements: CMake ≥ 3.16, a C++17 compiler.

### Linux (gcc)

```bash
sudo apt-get install g++ cmake pkg-config \
  libx11-dev libfreetype6-dev \
  libssh2-1-dev libarchive-dev libsmbclient-dev

cmake -B build -DCMAKE_BUILD_TYPE=Release -DWCM_DEP_VARIANT=shared
cmake --build build -j"$(nproc)"
```

Binary: `build/src/wcm`. Optional plugins land under `build/plugins/`.

Disable optional pieces if needed:

```bash
cmake -B build -DWITH_LIBSSH2=OFF -DWITH_LIBARCHIVE=OFF -DWITH_SMBCLIENT=OFF
```

### Windows (mingw-w64 via Carbide)

Build with the Carbide package manager (`carbide-pm.exe` / short name `cpm.exe`)
and the MinGW-w64 toolchain / libraries it installs.
Site: [carbide-x64.org](https://carbide-x64.org).

1. Put `carbide-pm.exe` in an empty folder — that folder is the **Carbide root**.
   `cpm.exe` is the same binary (created next to it by `cpm update --myself`,
   or you can copy/rename). There is no `--root` flag: the root is always
   `dirname(carbide-pm.exe)`.

2. Add `{root}\shared\bin` to `PATH` (Carbide does not change PATH for you).
   For a static tree, also use `{root}\static\bin` when building against it.

3. Refresh the index and install build dependencies (shared tree = default):

```bat
cpm update
cpm install -y mingw-w64-gcc cmake make pkgconf libssh2-dev libarchive-dev
```

   Runtime pieces (`libssh2`, `libarchive`, `zlib`, `libopenssl`, CRT, …) come
   in as dependencies of those packages. Preview the plan with `cpm plan …`
   before `-y` if you want.

4. Configure and build from the WCM source tree (cmd.exe example):

```bat
set CARBIDE_ROOT=D:\MyCarBide
set PATH=%CARBIDE_ROOT%\shared\bin;%PATH%
set CMAKE_PREFIX_PATH=%CARBIDE_ROOT%\shared

cmake -B build -G "MinGW Makefiles" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DWCM_DEP_VARIANT=shared ^
  -DCMAKE_PREFIX_PATH=%CMAKE_PREFIX_PATH%
cmake --build build -j %NUMBER_OF_PROCESSORS%
```

Binary: `build\src\wcm.exe`. With `WCM_DEP_VARIANT=shared`, optional plugins
are separate modules under `build\plugins\`.

#### Static dependencies

```bat
cpm update --static
cpm install -y --static mingw-w64-gcc cmake make pkgconf libssh2-dev libarchive-dev

set PATH=%CARBIDE_ROOT%\static\bin;%PATH%
set CMAKE_PREFIX_PATH=%CARBIDE_ROOT%\static

cmake -B build-static -G "MinGW Makefiles" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DWCM_DEP_VARIANT=static ^
  -DCMAKE_PREFIX_PATH=%CMAKE_PREFIX_PATH%
cmake --build build-static -j %NUMBER_OF_PROCESSORS%
```

`WCM_DEP_VARIANT=static` prefers static libraries and embeds enabled plugins
into `wcm` instead of separate modules.

`cpm` and `carbide-pm` are interchangeable. Useful extras: `cpm list --installed`,
`cpm list --available`, `cpm plan <packages…>`.

## Versioning

CMake cache variables:

- `WCM_VERSION` — upstream-style `MAJOR.MINOR.PATCH` (default `0.20.0`)
- `WCM_REVISION` — packaging revision (default `0`)

Full string: `${WCM_VERSION}-${WCM_REVISION}`.

## License

MIT. See [LICENSE](LICENSE).
