@echo off
REM ============================================================
REM  Compilation Windows — détecte MSVC ou MinGW automatiquement
REM ============================================================

where cl >nul 2>&1
if %errorlevel% == 0 (
    echo Compilateur détecté : MSVC
    cl /W4 /Fe:1_correct.exe  1_win_correct.c
    cl /W4 /Fe:2_deadlock.exe 2_win_deadlock.c
    cl /W4 /Fe:3_race.exe     3_win_race.c
) else (
    where gcc >nul 2>&1
    if %errorlevel% == 0 (
        echo Compilateur détecté : MinGW / gcc
        gcc -Wall -o 1_correct.exe  1_win_correct.c
        gcc -Wall -o 2_deadlock.exe 2_win_deadlock.c
        gcc -Wall -o 3_race.exe     3_win_race.c
    ) else (
        echo ERREUR : ni cl.exe ni gcc trouvé dans le PATH.
        echo Installe MinGW ou ouvre une Developer Command Prompt MSVC.
        exit /b 1
    )
)

echo.
echo Compilation terminée.
echo   1_correct.exe  → queue correcte
echo   2_deadlock.exe → se fige (Ctrl+C pour quitter)
echo   3_race.exe     → données corrompues
