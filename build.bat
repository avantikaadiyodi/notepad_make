@echo off
if not exist build mkdir build
echo Setting up Visual Studio Environment...
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat" x64

if %errorlevel% neq 0 (
    echo Failed to load Visual Studio environment.
    pause
    exit /b
)

echo Compiling Notepad Clone...
:: /Fo: Object file path (must end in backslash for directory)
:: /Fe: Executable path
cl main.cpp /Fo.\build\ /Fe.\build\notepad_clone.exe user32.lib gdi32.lib comdlg32.lib /link /SUBSYSTEM:WINDOWS

if %errorlevel% neq 0 (
    echo Compilation failed!
    pause
) else (
    echo Compilation successful! Run build\notepad_clone.exe to start.
)
