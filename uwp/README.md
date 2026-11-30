# OpenBOR UWP / Xbox — experimental port

Based on the latest official stable release, OpenBOR 4.0 build 7533,
tag `v7533` (`5c8261444de6b61f8e2ce6e79e3d86a2949e55bd`). The fork's
`master` preserves upstream; development happens on `port/uwp-v7533`.
This is an unofficial port, not an OpenBOR Team release.

## Status

The first Windows CI build is intended to identify remaining porting errors.
Neither successful compilation nor a generated MSIX proves the engine works
on an Xbox. No Xbox runtime test has been performed yet.

Implemented initial infrastructure:

- SDL2 WinRT entry point, x64 AppContainer target and Direct3D-capable SDL
  renderer (the legacy OpenGL backend is disabled).
- Local application data paths for Paks, Saves, Logs and ScreenShots.
- Initial directory enumeration and CRT compatibility layer.
- App memory budget through Windows.System.MemoryManager.
- Pinned vcpkg dependency recipes for SDL2, PNG/zlib and Vorbis/Ogg.
- Windows CI compilation, diagnostic logs, validated MSIX packaging and
  disposable test signing. Packaging only runs after a successful link.

Still pending: resolving errors exposed by CI; auditing all relative file
paths; PAK import/USB access; suspend/resume; Xbox controller/menu/audio/save
validation. WebM video playback is disabled in this first configuration.
No commercial game content or PAK is included.

## Automated build

Workflow: `.github/workflows/uwp-msix.yml`. Pushes to `port/uwp-v7533`
trigger it. See https://github.com/Cainareiss/openbor-uwp/actions.
The Windows runner uses Visual Studio 2022, its UWP C++ tools and Windows SDK.
The engine uses ClangCL with Ninja for legacy C compatibility (Visual Studio's
ClangCL UWP project toolset is unavailable on the runner); SDL2 WinRT dependencies
use MSVC because SDL requires C++/CX. Linux is used to edit and orchestrate,
not to pretend the Windows SDK is installed locally.

The diagnostic artifact is uploaded even on failure. The MSIX artifact is
only uploaded if compilation, packaging and signature verification succeed.

## Testing a successful artifact

Use an Xbox in Developer Mode, upload the MSIX through Device Portal and
provide the included x64 VCLibs dependency when needed. On Windows, trust
the included public test certificate before sideloading. This is a test
identity, not a Store certificate. A new disposable signing certificate is
created on every run, so cross-build in-place updates are not guaranteed.
Back up saves before reinstalling. Never distribute a private signing key.

The current path provider uses SDL_GetPrefPath. Inspect its actual LocalState
subdirectory through Device Portal; PAK import UI and USB access are pending.
Do not treat this preview as playable until launch, PAK loading, audio,
controller input and persistence have been tested on hardware.

## Local Windows reproduction

Reproduce the exact commands from the workflow, using its pinned vcpkg commit
and `uwp/triplets/x64-openbor-uwp.cmake`. Run `python uwp/generate_assets.py`
before configuring and `pwsh -File uwp/package.ps1` after linking Release.
Both steps fail instead of emitting a placeholder MSIX when prerequisites
are absent.
