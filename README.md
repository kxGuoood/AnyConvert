# AnyConvert

Windows C++/Qt demo for importing an HC binary file and identifying the HC Message IDs it contains.

## Current demo

- Select a local file and scan it in a background thread.
- Selecting a file or dropping a local file into the file field starts scanning automatically.
- Display scan progress while the file is being scanned.
- Recognize the eight HC Message IDs listed in the supplied protocol workbook.
- Count complete frames and report recognized but incomplete trailing candidates.
- Convert checked, CRC-valid frames for `HCRAWGNSSPVATB`, `HCINSPVATB`, `HCRAWODOB`, `HCRAWIMUB`, `HCRAWIMUVB`, and `HCINSPVATZCB` to NovAtel-style ASCII lines in a sibling `.asc` file, replacing the input extension (for example, `test.xxx` becomes `test.asc`). CRC-invalid frames are skipped and counted; checked IDs without an implemented converter produce a warning.
- Use each protocol's ASCII tag (binary suffix `B` changed to ASCII suffix `A`), print the message ID as four hexadecimal digits without `0x`, and print the calculated CRC32 as eight uppercase hexadecimal digits after `*`.
- Write fields in protocol order with field-specific decimal precision. `HCINSPVATZCB` `Reserved[16]` is emitted as one `0`; other UChar arrays are emitted as individual unsigned decimal byte values.

Frame scanning uses the `AA CC 48 43` sync word and the 22-byte HC header. Message Length and Message ID are decoded as little-endian values. The documented message length excludes the header and the four-byte CRC32 field. `HCINSPVATZCB` CRC32 uses the supplied reflected `0xEDB88320` algorithm with an initial value of zero, over the frame excluding its trailing CRC field.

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
