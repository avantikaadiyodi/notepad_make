@echo off
echo Setting up Visual Studio Environment...
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat" x64

if %errorlevel% neq 0 (
    echo Failed to load Visual Studio environment.
    pause
    exit /b
)

echo Compiling Notepad Clone...
cl main.cpp /Fe:notepad_clone.exe user32.lib gdi32.lib comdlg32.lib /link /SUBSYSTEM:WINDOWS

if %errorlevel% neq 0 (
    echo Compilation failed!
    pause
) else (
    echo Compilation successful! Run notepad_clone.exe to start.
)
