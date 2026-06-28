@echo off
where g++ >nul 2>nul
if %ERRORLEVEL% neq 0 (
    echo g++ not found in path
    pause
    exit /b 1
)

where windres >nul 2>nul
if %ERRORLEVEL% neq 0 (
    echo windres not in path
    pause
    exit /b 1
)

echo compiling resource...
windres resource.rc -O coff -o resource.res
if %ERRORLEVEL% neq 0 (
    pause
    exit /b 1
)

echo compiling
g++ -mwindows -municode -O2 -static -static-libgcc -static-libstdc++ -o steam-hours-farm.exe main.cpp resource.res -lurlmon -lgdiplus -lgdi32 -lcomctl32 -lole32 -ldwmapi -luxtheme -lshell32

if %ERRORLEVEL% equ 0 (
    echo gud
) else (
    echo fuh
)
pause