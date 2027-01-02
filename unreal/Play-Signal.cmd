@echo off
setlocal
rem Rehearse either side of room 405 without touching the campaign journal.
pushd "%~dp0" || exit /b 1
if not exist "Posadka35.exe" (
    echo Extract the whole Windows folder before starting the game.
    pause
    popd
    exit /b 1
)
chcp 65001 >nul
echo Посадка 35. Пробная поездка без записи в журнал.
echo За рулём Читырки — Царёв.
echo.
echo №77. Лот без цены
echo Доедь до гостиницы «Север». Остановись у метки и нажми E.
echo 1    Последние слова остались между Царёвым и отцом Бпанчика.
echo 2    Запись у мамы Бпанчика.
echo 3    Отец Бпанчика сам записал номер для трека.
echo.
echo №81. До границы района
echo Доедь до ДК на Энергетиков. Остановись у метки и выбери путь.
echo 4    Попробуй путь 3 к боксу Мамы.
echo 5    Попробуй путь 2 через дворы.
echo 6    Попробуй путь 1 по снимку. Успей до перекрытия поста.
echo.
echo Q    Выход
choice /C 123456Q /N /M "Выбери поездку: "
if errorlevel 7 goto done
if not errorlevel 1 goto done
if errorlevel 6 (set "route=-PosadkaReturnedTickets -PosadkaPost" & goto launch)
if errorlevel 5 (set "route=-PosadkaFreeSet -PosadkaPost" & goto launch)
if errorlevel 4 (set "route=-PosadkaPost" & goto launch)
if errorlevel 3 (set "route=-PosadkaReturnedTickets" & goto launch)
if errorlevel 2 (set "route=-PosadkaFreeSet" & goto launch)
if errorlevel 1 (set "route=" & goto launch)
:launch
start "" "%~dp0Posadka35.exe" -PosadkaChapters -PosadkaSignalTrial %route% -dx12 -fullscreen -ResX=1920 -ResY=1080 -ExecCmds="sg.GlobalIlluminationQuality 2,sg.ReflectionQuality 2,sg.ShadowQuality 2,sg.ResolutionQuality 75"
:done
popd
