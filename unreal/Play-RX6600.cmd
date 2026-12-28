@echo off
setlocal
rem Win64 Development. Session-only laptop preset. Keep the 1440p Shots capture separate.
pushd "%~dp0" || exit /b 1
if not exist "Posadka35.exe" (
    echo Extract the whole Windows folder before starting the game.
    pause
    exit /b 1
)
start "" "%~dp0Posadka35.exe" -dx12 -fullscreen -ResX=1920 -ResY=1080 -ExecCmds="sg.GlobalIlluminationQuality 2,sg.ReflectionQuality 2,sg.ShadowQuality 2,sg.ResolutionQuality 75"
popd
