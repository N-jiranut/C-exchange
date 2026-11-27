#include "ui.h"
#include "bot.h"

void ui_clear_screen(void) {
    printf(ANSI_CLEAR_SCREEN);
    fflush(stdout);
}

void ui_press_enter_to_continue(void) {
    printf("\n" ANSI_DIM "Press [ENTER] to return to dashboard..." ANSI_RESET);
    fflush(stdout);
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
    /* if stdin already had newline */
}

int ui_get_int(const char* prompt, int min_val, int max_val) {
    int val = 0;
    char buffer[64];
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            if (sscanf(buffer, "%d", &val) == 1 && val >= min_val && val <= max_val) {
                return val;
            }
        }
        printf(ANSI_FG_BRED "Invalid input! Please enter a number between %d and %d.\n" ANSI_RESET, min_val, max_val);
    }
}

double ui_get_double(const char* prompt, double min_val, double max_val) {
    double val = 0.0;
    char buffer[64];
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            if (sscanf(buffer, "%lf", &val) == 1 && val >= min_val && val <= max_val) {
                return val;
            }
        }
        printf(ANSI_FG_BRED "Invalid input! Please enter a value between %.2f and %.2f.\n" ANSI_RESET, min_val, max_val);
    }
}

/* Helper to render active client orders */
static void ui_render_client_orders(const OrderBook* ob) {
    printf(ANSI_BOLD ANSI_FG_BCYAN "--- YOUR ACTIVE RESTING ORDERS ---\n" ANSI_RESET);
    int count = 0;

    /* Check bids */
    const PriceLevel* pl = ob->bids;
    while (pl) {
        const Order* ord = pl->head;
        while (ord) {
            if (ord->user_id == CLIENT_USER_ID) {
                printf("  [ID: #%04d] " ANSI_FG_BGREEN "BUY  LIMIT" ANSI_RESET "  Price: $%10.2f | Remaining: %8.4f BTC\n",
                       ord->id, ord->price, order_remaining_qty(ord));
                count++;
            }
            ord = ord->next;
        }
        pl = pl->next;
    }

    /* Check asks */
    pl = ob->asks;
    while (pl) {
        const Order* ord = pl->head;
        while (ord) {
            if (ord->user_id == CLIENT_USER_ID) {
                printf("  [ID: #%04d] " ANSI_FG_BRED "SELL LIMIT" ANSI_RESET "  Price: $%10.2f | Remaining: %8.4f BTC\n",
                       ord->id, ord->price, order_remaining_qty(ord));
                count++;
            }
            ord = ord->next;
        }
        pl = pl->next;
    }

    if (count == 0) {
        printf(ANSI_DIM "  (No active resting orders in the book)\n" ANSI_RESET);
    }
    printf("\n");
}

void ui_render_dashboard(const Engine* engine, MarketScenario scenario) {
    ui_clear_screen();

    /* Header Banner */
    printf(ANSI_BG_DARKGRAY ANSI_FG_BWHITE ANSI_BOLD
           " ===================================================================================================== \n"
           "   C-EXCHANGE v1.0 // TERMINAL EDUCATIONAL TRADING SIMULATOR & LIMIT ORDER BOOK (CPE101)               \n"
           " ===================================================================================================== "
           ANSI_RESET "\n");

    /* Ticker Summary Bar */
    double best_bid = orderbook_get_best_bid(&engine->book);
    double best_ask = orderbook_get_best_ask(&engine->book);
    double spread = orderbook_get_spread(&engine->book);

    printf(ANSI_BOLD " TICKER: " ANSI_FG_BYELLOW "%-7s" ANSI_RESET " | "
           "LAST: " ANSI_BOLD ANSI_FG_BWHITE "$%-10.2f" ANSI_RESET " | "
           "HIGH: " ANSI_FG_BGREEN "$%-10.2f" ANSI_RESET " | "
           "LOW: " ANSI_FG_BRED "$%-10.2f" ANSI_RESET " | "
           "VOL: %-8.2f BTC | SPREAD: " ANSI_FG_BCYAN "$%-7.2f" ANSI_RESET "\n",
           ASSET_SYMBOL, engine->last_price, engine->session_high, engine->session_low,
           engine->total_session_volume, spread);

    printf(ANSI_DIM " SCENARIO: " ANSI_RESET ANSI_BOLD "%s\n" ANSI_RESET, bot_scenario_to_string(scenario));
    printf("-----------------------------------------------------------------------------------------------------\n");

    /* Two-column layout: Order Book (Left) vs Recent Trades (Right) */
    printf(ANSI_BOLD "%-50s | %-45s\n" ANSI_RESET,
           "             ORDER BOOK DEPTH (LOB)",
           "           RECENT MATCHED TRADES");
    printf("%-50s | %-45s\n",
           "  Side     Price ($)     Volume     Total ($) ",
           "  Time      Side     Price ($)     Quantity   ");
    printf("---------------------------------------------------+-------------------------------------------------\n");

    /* Collect top 5 asks and top 5 bids */
    const int MAX_LEVEL_DISPLAY = 5;
    const PriceLevel* ask_array[MAX_LEVEL_DISPLAY];
    int ask_count = 0;

    const PriceLevel* curr_ask = engine->book.asks;
    while (curr_ask && ask_count < MAX_LEVEL_DISPLAY) {
        ask_array[ask_count++] = curr_ask;
        curr_ask = curr_ask->next;
    }

    const PriceLevel* bid_array[MAX_LEVEL_DISPLAY];
    int bid_count = 0;
    const PriceLevel* curr_bid = engine->book.bids;
    while (curr_bid && bid_count < MAX_LEVEL_DISPLAY) {
        bid_array[bid_count++] = curr_bid;
        curr_bid = curr_bid->next;
    }

    int trade_total = 0;
    const Trade* trades = engine_get_recent_trades(engine, &trade_total);

    /* Print Asks (Displayed in reverse: highest ask on top down to best ask) */
    for (int i = ask_count - 1; i >= 0; i--) {
        const PriceLevel* pl = ask_array[i];
        double total_val = pl->price * pl->total_volume;

        char left_col[128];
        snprintf(left_col, sizeof(left_col), "  " ANSI_FG_BRED "ASK" ANSI_RESET "   %10.2f   %8.4f   %10.2f",
                 pl->price, pl->total_volume, total_val);

        char right_col[128] = "";
        int trade_idx = trade_total - 1 - (ask_count - 1 - i);
        if (trade_idx >= 0 && trade_idx < trade_total) {
            const Trade* t = &trades[trade_idx];
            char t_str[16];
            struct tm* tm_info = localtime(&t->timestamp);
            if (tm_info) strftime(t_str, sizeof(t_str), "%H:%M:%S", tm_info);
            else snprintf(t_str, sizeof(t_str), "--:--:--");

            const char* side_tag = (t->taker_side == SIDE_BUY) ? ANSI_FG_BGREEN "BUY " ANSI_RESET : ANSI_FG_BRED "SELL" ANSI_RESET;
            snprintf(right_col, sizeof(right_col), "  %s  %s  %10.2f   %8.4f", t_str, side_tag, t->price, t->quantity);
        }

        printf("%-59s | %s\n", left_col, right_col);
    }

    /* Spread Divider */
    char spread_str[256];
    snprintf(spread_str, sizeof(spread_str), "  " ANSI_FG_BYELLOW "--- SPREAD: $%.2f (Best Bid: $%.2f / Best Ask: $%.2f) ---" ANSI_RESET,
             spread, best_bid, best_ask);
    printf("%-78s |\n", spread_str);

    /* Print Bids (Best bid first downwards) */
    for (int i = 0; i < bid_count; i++) {
        const PriceLevel* pl = bid_array[i];
        double total_val = pl->price * pl->total_volume;

        char left_col[128];
        snprintf(left_col, sizeof(left_col), "  " ANSI_FG_BGREEN "BID" ANSI_RESET "   %10.2f   %8.4f   %10.2f",
                 pl->price, pl->total_volume, total_val);

        char right_col[128] = "";
        int trade_idx = trade_total - 1 - (ask_count + i);
        if (trade_idx >= 0 && trade_idx < trade_total) {
            const Trade* t = &trades[trade_idx];
            char t_str[16];
            struct tm* tm_info = localtime(&t->timestamp);
            if (tm_info) strftime(t_str, sizeof(t_str), "%H:%M:%S", tm_info);
            else snprintf(t_str, sizeof(t_str), "--:--:--");

            const char* side_tag = (t->taker_side == SIDE_BUY) ? ANSI_FG_BGREEN "BUY " ANSI_RESET : ANSI_FG_BRED "SELL" ANSI_RESET;
            snprintf(right_col, sizeof(right_col), "  %s  %s  %10.2f   %8.4f", t_str, side_tag, t->price, t->quantity);
        }

        printf("%-59s | %s\n", left_col, right_col);
    }

    printf("---------------------------------------------------+-------------------------------------------------\n");

    /* Portfolio Section */
    const Portfolio* port = &engine->client_portfolio;
    double equity = portfolio_get_total_equity(port, engine->last_price);
    double unrealized = portfolio_get_unrealized_pnl(port, engine->last_price);
    double win_rate = portfolio_get_win_rate(port);

    printf(ANSI_BOLD ANSI_FG_BYELLOW " PORTFOLIO & RISK MANAGEMENT (User Account #%d)\n" ANSI_RESET, port->user_id);
    printf("  Available Cash : " ANSI_BOLD ANSI_FG_BWHITE "$%-12.2f" ANSI_RESET " | Locked Cash  : $%-.2f USD\n",
           port->cash_balance, port->locked_cash);
    printf("  Available BTC  : " ANSI_BOLD ANSI_FG_BWHITE "%-13.4f" ANSI_RESET " | Locked BTC   : %-.4f BTC\n",
           port->asset_balance, port->locked_asset);
    printf("  Total Equity   : " ANSI_BOLD ANSI_FG_BCYAN "$%-12.2f" ANSI_RESET " | Avg Entry    : $%-.2f\n",
           equity, port->avg_buy_price);

    const char* real_color = (port->realized_pnl >= 0.0) ? ANSI_FG_BGREEN : ANSI_FG_BRED;
    const char* unreal_color = (unrealized >= 0.0) ? ANSI_FG_BGREEN : ANSI_FG_BRED;

    printf("  Realized P&L   : %s$%+-11.2f" ANSI_RESET " | Unrealized P&L: %s$%+-11.2f" ANSI_RESET " | Win Rate: %.1f%% (%d/%d trades)\n",
           real_color, port->realized_pnl, unreal_color, unrealized, win_rate, port->winning_trades, port->total_trades);
    printf("-----------------------------------------------------------------------------------------------------\n");

    /* Active Client Orders */
    ui_render_client_orders(&engine->book);

    /* Notification Status Bar */
    printf(ANSI_BG_DARKGRAY ANSI_FG_BWHITE " [STATUS NOTICE] " ANSI_RESET " %s\n", engine->status_message);
    printf("-----------------------------------------------------------------------------------------------------\n");

    /* Control Menu */
    printf(ANSI_BOLD " [1] Limit Order    [2] Market Order   [3] Cancel Order   [4] Step Tick (1x)\n"
           " [5] Auto-Tick Run  [6] Set Scenario   [7] Learning Guide [8] Save/Load Data\n"
           " [9] " ANSI_FG_BYELLOW "Trading Academy (Beginner Tutorial)" ANSI_RESET ANSI_BOLD "                   [0] Exit\n" ANSI_RESET);
    printf("=====================================================================================================\n");
}

void ui_show_guide(void) {
    ui_clear_screen();
    printf(ANSI_BG_DARKGRAY ANSI_FG_BWHITE ANSI_BOLD
           " ===================================================================================================== \n"
           "   C-EXCHANGE EDUCATIONAL GUIDE // FINANCIAL MARKET MECHANISMS & SYSTEMS PROGRAMMING                   \n"
           " ===================================================================================================== "
           ANSI_RESET "\n\n");

    printf(ANSI_BOLD ANSI_FG_BYELLOW "1. LIMIT ORDER BOOK (LOB) & DUAL DOUBLY LINKED LISTS\n" ANSI_RESET);
    printf("   - The Order Book is organized into sorted Price Levels:\n"
           "     * BIDS (Buyers) are sorted descending (Highest price first).\n"
           "     * ASKS (Sellers) are sorted ascending (Lowest price first).\n"
           "   - Each price level contains a Doubly Linked List acting as a FIFO queue.\n"
           "   - Orders at the same price are matched based on Price-Time Priority (whoever placed earlier gets filled first).\n\n");

    printf(ANSI_BOLD ANSI_FG_BYELLOW "2. LIMIT ORDER VS MARKET ORDER\n" ANSI_RESET);
    printf("   - Limit Order: Specifies both price and quantity. If no immediate counterparty is available,\n"
           "     the remaining portion rests on the book as 'Maker Liquidity'.\n"
           "   - Market Order: Requests immediate execution at best available market prices (Taker).\n"
           "     If liquidity is exhausted, unfilled quantity is cancelled.\n\n");

    printf(ANSI_BOLD ANSI_FG_BYELLOW "3. BID-ASK SPREAD & SLIPPAGE\n" ANSI_RESET);
    printf("   - Spread = (Best Ask - Best Bid). Narrow spread represents high liquidity; wide spread indicates low liquidity.\n"
           "   - Slippage: When placing large market orders, the trade consumes multiple price levels, causing the average\n"
           "     fill price to be worse than the initial best price.\n\n");

    printf(ANSI_BOLD ANSI_FG_BYELLOW "4. REALIZED VS UNREALIZED P&L\n" ANSI_RESET);
    printf("   - Realized P&L: Profit or loss locked in upon closing a position (selling BTC bought at lower/higher avg price).\n"
           "   - Unrealized P&L: 'Paper profit/loss' calculated as (Current Price - Avg Entry Price) * Total Asset Held.\n\n");

    printf(ANSI_BOLD ANSI_FG_BYELLOW "5. SYSTEMS PROGRAMMING & ZERO MEMORY LEAK\n" ANSI_RESET);
    printf("   - Dynamic Allocation: Every Order and PriceLevel is dynamically allocated with malloc().\n"
           "   - Strict Cleanup: When an order is filled or cancelled, its memory is immediately free()'d.\n"
           "   - Empty price levels are unlinked and freed dynamically to prevent memory bloat.\n"
           "   - Verified via Valgrind with zero byte memory leaks.\n\n");

    ui_press_enter_to_continue();
}
