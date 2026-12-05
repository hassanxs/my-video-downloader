# My Video Downloader

An independent, clean-room, cross-platform video downloader for Windows, macOS
and Linux. MIT-licensed.

> Not affiliated with, endorsed by, or derived from 4K Video Downloader+
> (4kdownload.com / OpenMedia).

## Status

Development milestones **M0–M10** implemented: shell, download engine,
YouTube/other parsers, FFmpeg media pipeline, media list/details/browser,
settings/control panel/license UI, subscriptions with client-side daily
limits, packaging/signing/notarization configuration, and the GitHub Pages
site in `docs/`. See `../clone-gap-study/implementation-plan.md` for the
roadmap, [packaging/README.md](packaging/README.md) for installer
instructions, and `docs/` for the website source.

## Requirements

* Qt 6.8 LTS (Core, Gui, Qml, Quick, Quick Controls 2, WebEngine, Sql, Network)
* CMake >= 3.21, a C++20 compiler
* vcpkg or Conan for dependencies (FFmpeg, OpenSSL)

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Run:

```bash
cmake --install build --prefix install
```

### Windows: deploy Qt runtime

The executable needs the Qt DLLs next to it. Build the `deploy` target (runs
`windeployqt`), or run it manually:

```bash
cmake --build build --target deploy
# or:
C:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe --debug --no-translations --qmldir qml build\my-video-downloader.exe
```

Without this you will see `Qt6Guid.dll was not found` when launching the exe.

## Packages

MSI/ZIP (Windows), DMG/TGZ (macOS) and DEB/RPM/TGZ/AppImage/Flatpak (Linux)
are produced from `packaging/` — see
[packaging/README.md](packaging/README.md). GitHub Releases are created
automatically for `v*` tags.

## Licence

MIT — see [LICENSE](LICENSE). Third-party components are listed in
[THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES).
