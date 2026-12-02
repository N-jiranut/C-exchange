@echo off
echo ==============================================
echo  Compiling C-Exchange for Windows (GCC)
echo ==============================================
if not exist data mkdir data
gcc -Wall -Wextra -std=c99 -Iinclude src\order.c src\orderbook.c src\portfolio.c src\storage.c src\engine.c src\bot.c src\ui.c src\chart.c src\tutorial.c src\main.c -o c-exchange.exe -lm
if %ERRORLEVEL% EQU 0 (
    echo.
    echo [OK] Build successful! You can now run: c-exchange.exe
) else (
    echo.
    echo [ERROR] Build failed! Please ensure GCC (MinGW) is installed and added to PATH.
)
