# Viz2.0, C++ port (public testing)

A C++ rewrite of Viz2.0 meant to behave like the Lua / LÖVE program in the repository root, which is kept unchanged.
It talks the same network protocol, so it also works with the Lua VizHelper.

## Build

Install MinGW-w64 (g++), CMake, Ninja and git, then run `build.bat`. It downloads the libraries into `cpp/deps`
(checked by SHA-256) and writes the program to `cpp/build/Viz2.0/`.

## Known differences from the Lua version

- Where the Lua version would show the LÖVE error screen, this one ignores the operation and carries on.
- A VizHelper that disappears within seconds of connecting is noticed sooner (a few seconds instead of about 40).
- 64-bit float WAV files do not load, and neither does the video paired with them: save them as 16-bit.
