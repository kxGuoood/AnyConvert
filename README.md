# AnyConvert

基于 C++ 和 Qt 的 Windows 桌面程序，用于识别 HC 二进制协议并将已支持的报文转换为 ASC 文本。

## 当前功能

- 选择本地文件，或将文件拖入输入框；导入后自动扫描并显示进度。
- 识别协议文档中定义的 8 种 HC Message ID，并统计完整报文数量；扫描结果也会报告未完整的报文候选。
- 在识别列表中勾选要转换的协议，点击“开始转换”后生成 ASC 文件。
- 当前支持转换以下 6 种协议：
  - `0x0101`：`HCRAWGNSSPVATB`
  - `0x0201`：`HCINSPVATB`
  - `0x0103`：`HCRAWODOB`
  - `0x0107`：`HCRAWIMUB`
  - `0x0108`：`HCRAWIMUVB`
  - `0x1201`：`HCINSPVATZCB`
- 其他已识别但尚未实现转换的协议会提示并跳过。
- 输入文件的扩展名会替换为 `.asc`，例如 `test.xxx` 会输出为同目录下的 `test.asc`。

## ASC 格式与校验

- 每行采用 NovAtel 风格：`#协议ASCII名称,Header字段;Body字段*CRC32`。
- ASCII 协议名称由二进制协议名称末尾的 `B` 改为 `A`；Message ID 输出为不带 `0x` 的 4 位十六进制数。
- Header 和 BODY 字段按协议定义的顺序输出，并使用对应的数值精度。
- `HCINSPVATZCB` 的 BODY 中，`age` 保留 1 位小数；`Reserved[16]` 固定输出为单个 `0`。其他 UChar 数组按顺序逐字节输出为无符号十进制数。
- 转换前会按 HC CRC32 算法校验报文。校验失败的报文不会写入 ASC 文件，并会在转换结果中计数。
- CRC32 使用反射多项式 `0xEDB88320`、初始值 `0`；计算范围是从 `AA CC 48 43` 起至末尾 CRC 字段之前。ASC 行末尾输出 8 位大写十六进制 CRC 值。

HC 通用 Header 长 22 字节。Message Length 和 Message ID 使用小端序；Message Length 表示 BODY 长度，不包含 Header 和 4 字节 CRC32。

## Windows 构建

以下命令以安装在 `C:\Qt` 下的 Qt 6.11.1 和 MinGW 13.1 工具链为例：

```powershell
$env:Path = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:Path
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:\Qt\6.11.1\mingw_64" -DCMAKE_CXX_COMPILER="C:\Qt\Tools\mingw1310_64\bin\g++.exe"
cmake --build build
ctest --test-dir build --output-on-failure
C:\Qt\6.11.1\mingw_64\bin\windeployqt.exe --release --no-translations build\AnyConvert.exe
.\build\AnyConvert.exe
```
