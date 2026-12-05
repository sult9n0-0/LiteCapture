# LiteCapture

**A lightweight Windows screen recorder built with C++ and Qt 6.**

LiteCapture is a native Windows screen capture and recording application focused on smooth desktop capture, low overhead, and a responsive live preview.

## Features

- [x] Native Windows desktop capture using DXGI Desktop Duplication
- [x] Real-time screen preview using Qt 6
- [x] Hardware-assisted desktop frame acquisition
- [x] Mouse cursor capture
- [x] Dedicated capture worker
- [x] Recording and encoding architecture
- [ ] Complete recording workflow
- [ ] Recording controls and settings
- [ ] Audio capture
- [ ] Configurable recording output

## Technology Stack

- **Language:** C++
- **UI Framework:** Qt 6
- **Build System:** CMake
- **Build Tool:** Ninja
- **Screen Capture:** DirectX Graphics Infrastructure (DXGI)
- **Video Encoding:** Windows Media Foundation
- **Platform:** Windows 10 / Windows 11

## Project Structure

```text
LiteCapture/
├── src/
│   ├── capture/
│   │   ├── DxgiCapture.cpp
│   │   ├── DxgiCapture.h
│   │   ├── ScreenCapture.cpp
│   │   └── ...
│   ├── core/
│   │   ├── EncoderWorker.cpp
│   │   ├── RecordingController.cpp
│   │   ├── RecordingSession.cpp
│   │   └── ...
│   ├── encoder/
│   │   ├── VideoEncoder.cpp
│   │   └── VideoEncoder.h
│   ├── PreviewPanel.cpp
│   ├── PreviewPanel.h
│   └── main.cpp
├── tests/
│   └── encoder_test.cpp
├── CMakeLists.txt
└── README.md
```

## Requirements

- Windows 10 or Windows 11
- C++ compiler with Windows SDK support
- Qt 6
- CMake
- Ninja
- DirectX / DXGI development libraries
- Windows Media Foundation

## Building

The project can be built using CMake.

### Configure

```powershell
cmake -S . -B build
```

### Compile

```powershell
cmake --build build
```

### Run

```powershell
.\build\LiteCapture.exe
```

If using MSYS2 UCRT64, make sure the Qt 6 development environment and compiler are available in your PATH.

## Current Development Status

LiteCapture is actively under development.

The current focus is building a performant capture pipeline using DXGI Desktop Duplication, keeping the preview responsive, and developing the recording and encoding architecture.

The project is not yet considered a finished production-ready screen recorder.

## Roadmap

- [x] Qt 6 application foundation
- [x] Live screen preview
- [x] DXGI desktop capture
- [x] Mouse cursor capture
- [x] Capture worker architecture
- [x] Initial encoder and recording components
- [ ] Optimize capture and preview performance
- [ ] Complete video recording workflow
- [ ] Add audio recording
- [ ] Add recording configuration
- [ ] Improve UI and user experience
- [ ] Release stable version

## License

License information will be added later.
