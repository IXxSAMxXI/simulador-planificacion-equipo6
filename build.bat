@echo off
rem ===========================================================================
rem  build.bat - Compila el motor, las pruebas, la demo y el simulador con MSVC
rem  (C++17, x64)
rem
rem  Alternativa a CMake en Windows. Uso: abrir "x64 Native Tools Command
rem  Prompt for VS 2026" (lo instalan las Build Tools), entrar a esta carpeta
rem  y ejecutar:  build
rem  Los ejecutables quedan en la carpeta bin\
rem
rem  Toma TODOS los .cpp de Core\, Core\algorithms\ y Utils\, asi que los
rem  archivos nuevos (round_robin.cpp, priority.cpp, metrics.cpp...) se
rem  compilan solos. El simulador completo (bin\simulador.exe) se compila
rem  cuando existe main.cpp en esta carpeta, junto con todos los .cpp de UI\.
rem ===========================================================================
setlocal
cd /d "%~dp0"

where cl >nul 2>nul
if errorlevel 1 (
    echo [ERROR] No se encontro el compilador cl.exe.
    echo Abra "x64 Native Tools Command Prompt for VS" y vuelva a ejecutar build.bat.
    exit /b 1
)

if not exist bin mkdir bin
if not exist bin\obj mkdir bin\obj

set FLAGS=/nologo /std:c++17 /EHsc /W4 /permissive- /utf-8 /O2 /I. /Fobin\obj\
set CORE=Core\*.cpp Core\algorithms\*.cpp Utils\*.cpp

echo Compilando pruebas del motor...
cl %FLAGS% %CORE% tests\test_core.cpp /Febin\test_core.exe
if errorlevel 1 goto error

echo Compilando pruebas de archivos y generacion de procesos...
cl %FLAGS% %CORE% tests\test_utils.cpp /Febin\test_utils.exe
if errorlevel 1 goto error

echo Compilando demo del motor...
cl %FLAGS% %CORE% demo\demo_motor.cpp /Febin\demo_motor.exe
if errorlevel 1 goto error

if exist main.cpp (
    echo Compilando el simulador completo...
    if exist UI\*.cpp (
        cl %FLAGS% %CORE% UI\*.cpp main.cpp /Febin\simulador.exe
    ) else (
        cl %FLAGS% %CORE% main.cpp /Febin\simulador.exe
    )
    if errorlevel 1 goto error
) else (
    echo [AVISO] Todavia no existe main.cpp: se omite bin\simulador.exe.
)

echo.
echo Listo. Ejecute bin\test_core.exe, bin\test_utils.exe y bin\demo_motor.exe
if exist bin\simulador.exe echo El simulador completo es bin\simulador.exe
exit /b 0

:error
echo.
echo [ERROR] La compilacion fallo. Revise los mensajes de arriba.
exit /b 1
