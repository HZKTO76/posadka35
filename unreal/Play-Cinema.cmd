@echo off
setlocal
rem Try mission 64 after the concert. Chapter progress stays in memory.
pushd "%~dp0" || exit /b 1
if not exist "Posadka35.exe" (
    echo Extract the whole Windows folder before starting the game.
    pause
    exit /b 1
)
chcp 65001 >nul
echo Посадка 35. После концерта. Пробная поездка без записи в журнал.
echo Доедь до ДК на Читырке за Царёва, остановись у входа и нажми E.
echo.
echo 1    Платный дуэт. В кассе 2 200 000.
echo 2    Бесплатное соло. В кассе 1 200 000.
echo 3    Возврат билетов и дуэт. В кассе 1 950 000.
echo Q    Выход
choice /C 123Q /N /M "Выбери историю: "
if errorlevel 4 goto done
if not errorlevel 1 goto done
if errorlevel 3 goto returned
if errorlevel 2 goto free
set "concert="
goto launch
:free
set "concert=-PosadkaFreeSet"
goto launch
:returned
set "concert=-PosadkaReturnedTickets"
:launch
start "" "%~dp0Posadka35.exe" -PosadkaChapters -PosadkaCinemaTrial %concert% -dx12 -fullscreen -ResX=1920 -ResY=1080 -ExecCmds="sg.GlobalIlluminationQuality 2,sg.ReflectionQuality 2,sg.ShadowQuality 2,sg.ResolutionQuality 75"
:done
popd
