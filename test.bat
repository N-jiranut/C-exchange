@echo off
echo ==============================================
echo  Compiling and Running Unit Tests on Windows
echo ==============================================
if not exist data mkdir data
gcc -Wall -Wextra -std=c99 -Iinclude src\order.c src\orderbook.c src\portfolio.c src\storage.c src\engine.c src\bot.c src\ui.c src\chart.c src\tutorial.c tests\test_engine.c -o run_tests.exe -lm
if %ERRORLEVEL% EQU 0 (
    run_tests.exe
) else (
    echo [ERROR] Test build failed!
)
