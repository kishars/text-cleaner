@echo off
setlocal
call "D:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
cl /nologo /utf-8 /EHsc /O2 /W3 /DUNICODE /D_UNICODE /MD text_cleaner.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comctl32.lib
endlocal
