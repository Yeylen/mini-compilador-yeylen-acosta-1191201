@echo off
echo ============================================
echo  Compilando Yeylen Proyecto
echo ============================================
echo.

cmake -S . -B build -G Ninja
if errorlevel 1 goto :fin

cmake --build build
if errorlevel 1 goto :fin

echo.
echo Listo. Ejecutable generado en:
echo build\yeylenproyecto.exe

:fin
pause
