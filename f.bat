@echo off
set CMAKE="C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
%CMAKE% --build build --config Release
if %errorlevel% neq 0 (
    echo Build FAILED
    pause
)
