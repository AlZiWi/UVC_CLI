# UVC_CLI

CLI for libuvc to control, stream, and record USB cameras (frame-based).
Supports FPS, resolution, exposure, and trigger settings.

Note: Requires root on macOS.

## Requirements

### macOS

- Xcode Command Line Tools
- CMake 3.16 or newer
- Homebrew

Install libusb and pkg-config with:

```sh
brew install libusb pkgconf
```

The preview functionality is optional. To build it, also install OpenCV:

```sh
brew install opencv
```

### Windows

Install Visual Studio 2019 with the C++ workload, CMake 3.20 or newer, and
[vcpkg](https://github.com/microsoft/vcpkg). Set `VCPKG_ROOT` to the vcpkg
checkout and bootstrap it from PowerShell:

```powershell
$env:VCPKG_ROOT = "C:\src\vcpkg"
& "$env:VCPKG_ROOT\bootstrap-vcpkg.bat"
```

The vcpkg manifest installs libusb automatically; this repository builds its
Windows-compatible libuvc source from `third_party/libuvc`.

## Build

### macOS

The default build does not use OpenCV:

```sh
cmake -S . -B build
cmake --build build
```

To include the OpenCV preview functionality:

```sh
cmake -S . -B build-preview -DUVC_ENABLE_PREVIEW=ON
cmake --build build-preview
```

The resulting executable is `build/libuvc_util` or
`build-preview/libuvc_util`

### Windows

Configure and build with:

```powershell
cmake --preset windows-vcpkg
cmake --build build-vcpkg-vs2019 --config Release
```

The resulting executable is `build-vcpkg-vs2019/Release/libuvc_util.exe`. On Windows, the preview option is not supported.
If libusb is installed outside Homebrew's standard prefix, pass its pkg-config
location when configuring, for example:

```sh
PKG_CONFIG_PATH=/path/to/libusb/lib/pkgconfig:$PKG_CONFIG_PATH \
  cmake -S . -B build
```

## Usage

Note: Requires root on macOS due to an inherent limitation in libusb.

To view all options, run without arguments:

```sh
./build/libuvc_util
```

Print the release version:

```sh
./build/libuvc_util -version
./build/libuvc_util -v
```

List connected cameras:

```sh
./build/libuvc_util -list
```

Capture a camera by its product or serial name:

```sh
./build/libuvc_util "Camera Name" -out=frames
```

When built with `UVC_ENABLE_PREVIEW=ON`, display the stream with metadata:

```sh
./build-preview/libuvc_util "Camera Name" -preview
```

Press Q to quit the preview.

The trigger option must be explicit (`-trigger=true` or `-trigger=false`).
When omitted, the camera trigger property is left unchanged. Numeric and
string options use the `-arg=value` format.
