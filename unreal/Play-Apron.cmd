@echo off
setlocal
rem Try mission 73 after the hangar. Chapter progress stays in memory.
pushd "%~dp0" || exit /b 1
if not exist "Posadka35.exe" (
    echo Extract the whole Windows folder before starting the game.
    pause
    exit /b 1
)
chcp 65001 >nul
echo Посадка 35. Музыку выключи. Пробная поездка без записи в журнал.
echo Доедь до перрона «Сосен» за Царёва. Останови Читырку и нажми E.
echo.
echo 1    ДК. Механик спасён, плёнка у Утюга.
echo 2    Поле. Механик не ответил, плёнки нет.
echo 3    Поле. Механик спасён, плёнка у Утюга.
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
start "" "%~dp0Posadka35.exe" -PosadkaChapters -PosadkaApronTrial %concert% -dx12 -fullscreen -ResX=1920 -ResY=1080 -ExecCmds="sg.GlobalIlluminationQuality 2,sg.ReflectionQuality 2,sg.ShadowQuality 2,sg.ResolutionQuality 75"
:done
popd
