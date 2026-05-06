# TextCleaner 文本清理工具

一款用于快速清理文本冗余内容的小工具，提供 **Windows 原生 C++ 版** 与 **Python (Tkinter) 版** 两种实现。

## 功能

- 去除换行
- 去除行首缩进
- 去除 Markdown 格式（标题、粗体、斜体、代码块、链接、列表、表格、HTML 标签等）
- 合并多余空格并 trim
- 保留段落间距（双换行）
- 实时预览 + 字数统计
- 一键复制结果

## C++ 版本

现代化 Win32 自绘 UI，圆角卡片、渐变标题栏、owner-draw 复选框与按钮。

### 编译

需要 Visual Studio 2022（安装 "使用 C++ 的桌面开发" 工作负载），然后双击 `build.bat`，或在任意终端里运行：

```
build.bat
```

脚本会自动调用 `vcvars64.bat` 并执行：

```
cl /utf-8 /EHsc /O2 /MD text_cleaner.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comctl32.lib
```

> 注意：`build.bat` 里的 VS 路径为 `D:\Program Files\Microsoft Visual Studio\2022\Community`，按你本机实际位置调整。

### 运行

直接双击 `text_cleaner.exe`。点击右上角"设置"按钮可显示字号滑条（70%–180%），调整除标题以外的所有文本大小。

## Python 版本

依赖标准库 Tkinter，无需第三方包：

```
python text_cleaner.py
```

## License

Copyright © kishars 2026-2030
