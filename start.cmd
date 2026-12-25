@echo off
setlocal
cd /d "%~dp0"
chcp 65001 >nul
where g++ >nul 2>nul
if errorlevel 1 (
 echo g++ not found. See START.md
 pause
 exit /b 1
)
echo Building calculator...
g++ -std=c++17 receivables.cpp -o calc.exe
if errorlevel 1 goto done
calc.exe --test
if errorlevel 1 goto done
echo Building REST server...
g++ -std=c++17 -DNOMINMAX -pthread main.cpp -o rest_server.exe -lws2_32
if errorlevel 1 goto done
echo Open http://127.0.0.1:8080/
rest_server.exe
:done
pause
