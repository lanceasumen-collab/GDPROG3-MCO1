@echo off
setlocal
cd /d "%~dp0"

rem ---- Locate the compiler -------------------------------------------------
set "GXX=g++"
where g++ >nul 2>nul
if errorlevel 1 (
    if exist "C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe" (
        set "GXX=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe"
    ) else (
        echo Could not find g++.
        echo Install MinGW-w64 or add its bin folder to PATH.
        pause
        exit /b 1
    )
)

set "OUT=exe\DoromonG.exe"

rem ---- Warn early if the exe is locked by a running game ------------------
if exist "%OUT%" (
    move /y "%OUT%" "%OUT%.tmp" >nul 2>nul
    if errorlevel 1 (
        echo %OUT% is in use. Close DoromonG.exe first, then run this again.
        pause
        exit /b 1
    )
    move /y "%OUT%.tmp" "%OUT%" >nul
)

rem ---- Compile --------------------------------------------------------------
echo Compiling Doromon G with %GXX% ...
echo This can take a minute or two. Please wait.
echo.

"%GXX%" -std=c++11 -O2 -Wall ^
  src\main.cpp src\GameApp.cpp src\BattleManager.cpp src\Doromon.cpp src\Player.cpp src\TurnAction.cpp ^
  src\imgui\imgui.cpp src\imgui\imgui_draw.cpp src\imgui\imgui_tables.cpp src\imgui\imgui_widgets.cpp ^
  src\imgui\imgui_impl_win32.cpp src\imgui\imgui_impl_opengl3.cpp ^
  -Isrc -Isrc\imgui ^
  -lopengl32 -lgdi32 -ldwmapi -luser32 ^
  -o "%OUT%"

if errorlevel 1 (
    echo.
    echo Build failed. See the compiler messages above.
    pause
    exit /b 1
)

echo.
echo Built %OUT% successfully.
pause
