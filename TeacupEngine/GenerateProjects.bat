@echo off
setlocal

"%~dp0vendor\premake\premake5.exe" --file="%~dp0premake5.lua" vs2022
if errorlevel 1 (
    echo.
    echo Premake failed.
    pause
    exit /b 1
)

echo.
echo Generated TeacupEngine.sln
pause
