# AnyConvert

Windows C++/Qt demo for importing an HC binary file and identifying the HC Message IDs it contains.

## Current demo

- Select a local file and scan it in a background thread.
- Selecting a file or dropping a local file into the file field starts scanning automatically.
- Display scan progress while the file is being scanned.
- Recognize the eight HC Message IDs listed in the supplied protocol workbook.
- Count complete frames and report recognized but incomplete trailing candidates.

Frame scanning uses the `AA CC 48 43` sync word and the 22-byte HC header. Message Length and Message ID are decoded as little-endian values. The documented message length excludes the header and the four-byte CRC32 field. CRC values are not verified in this UI demo.

## Build on Windows

The commands below assume Qt 6.11.1 and its MinGW 13.1 toolchain are installed under `C:\Qt`.

```powershell
$env:Path = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:Path
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:\Qt\6.11.1\mingw_64" -DCMAKE_CXX_COMPILER="C:\Qt\Tools\mingw1310_64\bin\g++.exe"
cmake --build build
ctest --test-dir build --output-on-failure
C:\Qt\6.11.1\mingw_64\bin\windeployqt.exe --release --no-translations build\AnyConvert.exe
.\build\AnyConvert.exe
```
