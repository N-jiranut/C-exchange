#include "common.h"
#include "engine.h"
#include "bot.h"
#include "storage.h"
#include "ui.h"
#include "tutorial.h"

#ifdef _WIN32
#include <windows.h>
static void sleep_ms(int ms) {
    Sleep(ms);
}
static void init_terminal(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= 0x0004; /* ENABLE_VIRTUAL_TERMINAL_PROCESSING for ANSI colors */
            SetConsoleMode(hOut, dwMode);
        }
    }
}
#else
#include <time.h>
static void sleep_ms(int ms) {
    struct timespec req;
    req.tv_sec = ms / 1000;
    req.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&req, NULL);
}
static void init_terminal(void) {
    /* POSIX terminals support ANSI escape sequences natively */
}
#endif

static void handle_place_limit_order(Engine* engine) {
    printf("\n" ANSI_BOLD ANSI_FG_BCYAN "--- PLACE LIMIT ORDER ---" ANSI_RESET "\n");
    int side_choice = ui_get_int("Select Side [1: BUY, 2: SELL]: ", 1, 2);
    OrderSide side = (side_choice == 1) ? SIDE_BUY : SIDE_SELL;

    double price = ui_get_double("Enter Limit Price (USD): ", 1.0, 1000000.0);
    double qty = ui_get_double("Enter Quantity (BTC): ", 0.0001, 1000.0);

    int order_id = 0;
    engine_submit_order(engine, CLIENT_USER_ID, side, ORDER_LIMIT, price, qty, &order_id);
}

static void handle_place_market_order(Engine* engine) {
    printf("\n" ANSI_BOLD ANSI_FG_BCYAN "--- PLACE MARKET ORDER ---" ANSI_RESET "\n");
    int side_choice = ui_get_int("Select Side [1: BUY, 2: SELL]: ", 1, 2);
    OrderSide side = (side_choice == 1) ? SIDE_BUY : SIDE_SELL;

    double qty = ui_get_double("Enter Quantity (BTC): ", 0.0001, 1000.0);

    int order_id = 0;
    engine_submit_order(engine, CLIENT_USER_ID, side, ORDER_MARKET, 0.0, qty, &order_id);
}

static void handle_cancel_order(Engine* engine) {
    printf("\n" ANSI_BOLD ANSI_FG_BCYAN "--- CANCEL ACTIVE ORDER ---" ANSI_RESET "\n");
    int side_choice = ui_get_int("Select Side of Order [1: BUY, 2: SELL]: ", 1, 2);
    OrderSide side = (side_choice == 1) ? SIDE_BUY : SIDE_SELL;

    int order_id = ui_get_int("Enter Order ID to cancel: ", 1, 999999);
    engine_cancel_order(engine, order_id, side, CLIENT_USER_ID);
}

static void handle_auto_tick(Engine* engine, MarketScenario scenario) {
    int ticks = ui_get_int("Enter number of ticks to simulate (1 - 50): ", 1, 50);
    int delay_ms = ui_get_int("Enter animation delay per tick in milliseconds (50 - 1000 ms, recommended 200): ", 50, 1000);

    for (int i = 1; i <= ticks; i++) {
        bot_tick(engine, scenario);
        char buf[128];
        snprintf(buf, sizeof(buf), "Auto-Tick simulation in progress... (%d/%d ticks)", i, ticks);
        engine_set_status(engine, buf);
        ui_render_dashboard(engine, scenario);
        sleep_ms(delay_ms);
    }

    char buf[128];
    snprintf(buf, sizeof(buf), "Completed auto-tick simulation of %d market ticks.", ticks);
    engine_set_status(engine, buf);
}

static MarketScenario handle_set_scenario(MarketScenario current) {
    printf("\n" ANSI_BOLD ANSI_FG_BCYAN "--- SELECT MARKET SCENARIO ---" ANSI_RESET "\n");
    printf("  [1] Normal Balanced Market (Random Walk)\n");
    printf("  [2] Bull Market (Heavy Buyer Pressure & Upward Momentum)\n");
    printf("  [3] Panic Dump (Heavy Seller Panic & High Slippage)\n");
    int choice = ui_get_int("Select scenario (1 - 3): ", 1, 3);

    switch (choice) {
        case 1: return SCENARIO_NORMAL;
        case 2: return SCENARIO_BULL;
        case 3: return SCENARIO_PANIC_DUMP;
        default: return current;
    }
}

static void handle_storage_menu(Engine* engine) {
    printf("\n" ANSI_BOLD ANSI_FG_BCYAN "--- DATA & PERSISTENCE MENU ---" ANSI_RESET "\n");
    printf("  [1] Save User Portfolio to %s\n", PATH_USER_DATA);
    printf("  [2] Reload User Portfolio from %s\n", PATH_USER_DATA);
    printf("  [3] Reset Portfolio to Default ($10,000 USD / 0 BTC)\n");
    printf("  [4] Clear Transaction Audit Log (%s)\n", PATH_TRADE_LOG);
    printf("  [0] Back to Dashboard\n");

    int choice = ui_get_int("Enter choice (0 - 4): ", 0, 4);
    if (choice == 1) {
        if (storage_save_portfolio(&engine->client_portfolio, PATH_USER_DATA)) {
            engine_set_status(engine, "Success: Portfolio saved to disk.");
        } else {
            engine_set_status(engine, "Error: Failed to save portfolio.");
        }
    } else if (choice == 2) {
        if (storage_load_portfolio(&engine->client_portfolio, PATH_USER_DATA)) {
            engine_set_status(engine, "Success: Portfolio loaded from disk.");
        } else {
            engine_set_status(engine, "Notice: No saved portfolio found on disk.");
        }
    } else if (choice == 3) {
        portfolio_init(&engine->client_portfolio, CLIENT_USER_ID, DEFAULT_CASH, DEFAULT_ASSET);
        engine_set_status(engine, "Success: Portfolio reset to initial default.");
    } else if (choice == 4) {
        if (storage_clear_log(PATH_TRADE_LOG)) {
            engine_set_status(engine, "Success: Transaction log cleared.");
        } else {
            engine_set_status(engine, "Error: Failed to clear transaction log.");
        }
    }
}

int main(void) {
    init_terminal();
    srand((unsigned int)time(NULL));

    Engine engine;
    engine_init(&engine);

    /* Attempt to load existing user portfolio from data folder */
    if (storage_load_portfolio(&engine.client_portfolio, PATH_USER_DATA)) {
        engine_set_status(&engine, "Welcome back! Existing portfolio loaded from disk.");
    }

    /* Seed the initial order book with realistic bot liquidity */
    bot_init_market(&engine, DEFAULT_PRICE, 7);

    MarketScenario scenario = SCENARIO_NORMAL;
    bool running = true;

    while (running) {
        ui_render_dashboard(&engine, scenario);

        int choice = ui_get_int(ANSI_BOLD "Enter command [0 - 9]: " ANSI_RESET, 0, 9);

        switch (choice) {
            case 1:
                handle_place_limit_order(&engine);
                break;
            case 2:
                handle_place_market_order(&engine);
                break;
            case 3:
                handle_cancel_order(&engine);
                break;
            case 4:
                bot_tick(&engine, scenario);
                engine_set_status(&engine, "Advanced market simulation by 1 tick.");
                break;
            case 5:
                handle_auto_tick(&engine, scenario);
                break;
            case 6:
                scenario = handle_set_scenario(scenario);
                engine_set_status(&engine, "Market scenario updated.");
                break;
            case 7:
                ui_show_guide();
                break;
            case 8:
                handle_storage_menu(&engine);
                break;
            case 9:
                tutorial_start();
                break;
            case 0:
                running = false;
                break;
            default:
                break;
        }
    }

    /* Auto-save portfolio on clean exit */
    storage_save_portfolio(&engine.client_portfolio, PATH_USER_DATA);

    /* Free all allocated memory (Zero Memory Leak) */
    engine_cleanup(&engine);

    ui_clear_screen();
    printf(ANSI_BOLD ANSI_FG_BGREEN "Thank you for using C-Exchange Educational Simulator!\n" ANSI_RESET);
    printf("Portfolio data saved to %s.\n", PATH_USER_DATA);
    printf("Goodbye!\n\n");

    return 0;
}
