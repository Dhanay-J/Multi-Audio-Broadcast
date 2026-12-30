# Multi Audio Broadcast

Cross-platform tool that multicasts the default output device's audio
to all other playback devices. Windows uses WASAPI loopback; Linux uses
PulseAudio/PipeWire monitor sources.

## Dependencies (fetched automatically via CMake)

- raylib 5.5 (GUI)
- spdlog 1.15.1 (logging, header-only)
- miniaudio (bundled in `src/deps`)

## Build

* Linux
```bash
    uv run .\build.py
    uv run .\build.py installer
```

* Windows
```bash
# In Msys-MINGW64 console
.venv/Scripts/python.exe build.py
```
```bash
# In normal powershell
uv run .\build.py installer
```