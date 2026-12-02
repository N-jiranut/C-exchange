#include "ui.h"
#include "bot.h"
#include "chart.h"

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

void ui_show_limit_price_assistant(const Engine* engine, OrderSide side) {
    if (!engine) return;

    const Portfolio* port = &engine->client_portfolio;
    double best_bid = orderbook_get_best_bid(&engine->book);
    double best_ask = orderbook_get_best_ask(&engine->book);
    double last = engine->last_price;

    if (best_bid <= 0.0) best_bid = last;
    if (best_ask <= 0.0) best_ask = last;

    printf("\n" ANSI_BOLD ANSI_FG_BYELLOW "--- PRICE ASSISTANT (%s LIMIT) ---" ANSI_RESET "\n",
           (side == SIDE_BUY) ? "BUY" : "SELL");
    printf("  Market Now : Best Bid " ANSI_FG_BGREEN "$%.2f" ANSI_RESET
           " | Best Ask " ANSI_FG_BRED "$%.2f" ANSI_RESET
           " | Last $%.2f\n", best_bid, best_ask, last);

    if (side == SIDE_BUY) {
        double max_btc = (best_ask > 1e-9) ? (port->cash_balance / best_ask) : 0.0;
        double dip_price = best_bid * 0.99;    /* -1.0% below Best Bid */

        printf("  Your Cash  : " ANSI_BOLD "$%.2f USD" ANSI_RESET
               " (Approx. max %.4f BTC at Best Ask)\n", port->cash_balance, max_btc);
        printf("  Suggested Buy Prices (USD/UNIT):\n");
        printf("    " ANSI_FG_BGREEN "[PROFIT / DIP BUY] " ANSI_RESET
               "$%-10.2f  (-1.0%% below Bid: wait cheaper, Maker)\n", dip_price);
        printf("    " ANSI_FG_BYELLOW "[NORMAL / QUEUE]   " ANSI_RESET
               "$%-10.2f  (At Best Bid: standard buy queue, Maker)\n", best_bid);
        printf("    " ANSI_FG_BCYAN   "[INSTANT FILL]     " ANSI_RESET
               "$%-10.2f  (At Best Ask: buy immediately now, Taker)\n", best_ask);
        printf("    " ANSI_FG_BRED    "[LOSS / OVERPAY]   " ANSI_RESET
               ">$%-9.2f  (Above Best Ask: paying more than market)\n", best_ask);
    } else {
        double avail_btc = port->asset_balance;
        double avg_entry = port->avg_buy_price;

        printf("  Your BTC   : " ANSI_BOLD "%.4f BTC" ANSI_RESET
               " | Avg Entry: " ANSI_FG_BCYAN "$%.2f" ANSI_RESET "\n", avail_btc, avg_entry);

        if (avail_btc <= 1e-8) {
            printf(ANSI_FG_BRED "  Notice: You currently have 0.0000 BTC available to sell.\n" ANSI_RESET);
        }

        if (avg_entry > 1e-6) {
            double profit_p = avg_entry * 1.02;    /* +2.0% Take Profit */
            double loss_p = avg_entry * 0.98;      /* -2.0% Stop Loss */
            double qty_ref = (avail_btc > 1e-8) ? avail_btc : 1.0;
            const char* qty_lbl = (avail_btc > 1e-8) ? "all BTC" : "1 BTC";

            double pnl_profit = (profit_p - avg_entry) * qty_ref;
            double pnl_normal = (best_ask - avg_entry) * qty_ref;
            double pnl_instant = (best_bid - avg_entry) * qty_ref;
            double pnl_loss = (loss_p - avg_entry) * qty_ref;

            const char* norm_col = (pnl_normal >= 0.0) ? ANSI_FG_BGREEN : ANSI_FG_BRED;
            const char* inst_col = (pnl_instant >= 0.0) ? ANSI_FG_BGREEN : ANSI_FG_BRED;

            printf("  Suggested Sell Prices (USD/UNIT | Est. P&L for %s):\n", qty_lbl);
            printf("    " ANSI_FG_BGREEN  "[PROFIT  (+2.0%%)] " ANSI_RESET
                   "$%-10.2f  -> Est. " ANSI_FG_BGREEN "$%+.2f" ANSI_RESET " (Take Profit target)\n",
                   profit_p, pnl_profit);
            printf("    " ANSI_FG_BYELLOW "[NORMAL (Market)] " ANSI_RESET
                   "$%-10.2f  -> Est. %s$%+.2f" ANSI_RESET " (At Best Ask, Maker)\n",
                   best_ask, norm_col, pnl_normal);
            printf("    " ANSI_FG_BCYAN   "[INSTANT (Now)]   " ANSI_RESET
                   "$%-10.2f  -> Est. %s$%+.2f" ANSI_RESET " (At Best Bid, Taker)\n",
                   best_bid, inst_col, pnl_instant);
            printf("    " ANSI_FG_BWHITE  "[BREAK-EVEN (0%%)] " ANSI_RESET
                   "$%-10.2f  -> Est. $0.00  (Same as Avg Entry)\n", avg_entry);
            printf("    " ANSI_FG_BRED    "[LOSS    (-2.0%%)] " ANSI_RESET
                   "$%-10.2f  -> Est. " ANSI_FG_BRED "$%+.2f" ANSI_RESET " (Stop-Loss / Cut loss)\n",
                   loss_p, pnl_loss);
        } else {
            printf("  Suggested Sell Prices (USD/UNIT, based on current market):\n");
            printf("    " ANSI_FG_BGREEN  "[HIGHER (+2.0%%)]  " ANSI_RESET
                   "$%-10.2f  (Wait for higher market price, Maker)\n", best_ask * 1.02);
            printf("    " ANSI_FG_BYELLOW "[NORMAL (Market)] " ANSI_RESET
                   "$%-10.2f  (At Best Ask, Maker)\n", best_ask);
            printf("    " ANSI_FG_BRED    "[LOWER  (-2.0%%)]  " ANSI_RESET
                   "$%-10.2f  (Below market / quick sell)\n", best_bid * 0.98);
        }
    }
    printf("\n");
}

void ui_show_limit_qty_hint(const Engine* engine, OrderSide side, double chosen_price) {
    if (!engine || chosen_price <= 1e-9) return;

    const Portfolio* port = &engine->client_portfolio;
    double best_bid = orderbook_get_best_bid(&engine->book);
    double best_ask = orderbook_get_best_ask(&engine->book);

    if (side == SIDE_BUY) {
        double max_qty = port->cash_balance / chosen_price;
        const char* status = (best_ask > 0.0 && chosen_price >= best_ask)
                             ? ANSI_FG_BCYAN "INSTANT FILL (crosses Best Ask)" ANSI_RESET
                             : ANSI_FG_BGREEN "MAKER (waits in Order Book)" ANSI_RESET;
        printf("  -> At $%.2f: Max affordable = " ANSI_BOLD "%.4f BTC" ANSI_RESET
               " | Order type: %s\n", chosen_price, max_qty, status);
    } else {
        double avg = port->avg_buy_price;
        const char* status = (best_bid > 0.0 && chosen_price <= best_bid)
                             ? ANSI_FG_BCYAN "INSTANT FILL (crosses Best Bid)" ANSI_RESET
                             : ANSI_FG_BYELLOW "MAKER (waits in Order Book)" ANSI_RESET;
        if (avg > 1e-6) {
            double diff = chosen_price - avg;
            double pct = (diff / avg) * 100.0;
            const char* col = (diff > 1e-4) ? ANSI_FG_BGREEN : (diff < -1e-4 ? ANSI_FG_BRED : ANSI_FG_BYELLOW);
            const char* tag = (diff > 1e-4) ? "PROFIT" : (diff < -1e-4 ? "LOSS" : "BREAK-EVEN");
            printf("  -> At $%.2f vs Avg Entry $%.2f: %s%s (%+.2f%% / $%+.2f per BTC)" ANSI_RESET
                   " | Available: %.4f BTC | %s\n",
                   chosen_price, avg, col, tag, pct, diff, port->asset_balance, status);
        } else {
            printf("  -> At $%.2f: Available = " ANSI_BOLD "%.4f BTC" ANSI_RESET
                   " | Order type: %s\n", chosen_price, port->asset_balance, status);
        }
    }
}

void ui_show_market_order_assistant(const Engine* engine, OrderSide side) {
    if (!engine) return;

    const Portfolio* port = &engine->client_portfolio;
    double best_bid = orderbook_get_best_bid(&engine->book);
    double best_ask = orderbook_get_best_ask(&engine->book);

    printf("\n" ANSI_BOLD ANSI_FG_BYELLOW "--- MARKET ORDER ASSISTANT (%s NOW) ---" ANSI_RESET "\n",
           (side == SIDE_BUY) ? "BUY" : "SELL");

    if (side == SIDE_BUY) {
        double est_price = (best_ask > 0.0) ? best_ask : engine->last_price;
        double max_qty = (est_price > 1e-9) ? (port->cash_balance / est_price) : 0.0;
        printf("  Est. Fill Price : " ANSI_FG_BRED "$%.2f" ANSI_RESET " (Best Ask - executes immediately)\n", est_price);
        printf("  Available Cash  : " ANSI_BOLD "$%.2f USD" ANSI_RESET " (Approx. max %.4f BTC)\n",
               port->cash_balance, max_qty);
        printf(ANSI_DIM "  Tip: Large orders may consume deeper ask levels (Slippage).\n" ANSI_RESET);
    } else {
        double est_price = (best_bid > 0.0) ? best_bid : engine->last_price;
        printf("  Est. Fill Price : " ANSI_FG_BGREEN "$%.2f" ANSI_RESET " (Best Bid - executes immediately)\n", est_price);
        printf("  Available BTC   : " ANSI_BOLD "%.4f BTC" ANSI_RESET
               " | Avg Entry: " ANSI_FG_BCYAN "$%.2f" ANSI_RESET "\n",
               port->asset_balance, port->avg_buy_price);

        if (port->avg_buy_price > 1e-6 && port->asset_balance > 1e-8) {
            double diff = est_price - port->avg_buy_price;
            double pct = (diff / port->avg_buy_price) * 100.0;
            double total_est = diff * port->asset_balance;
            const char* col = (diff > 1e-4) ? ANSI_FG_BGREEN : (diff < -1e-4 ? ANSI_FG_BRED : ANSI_FG_BYELLOW);
            const char* tag = (diff > 1e-4) ? "PROFIT" : (diff < -1e-4 ? "LOSS" : "BREAK-EVEN");
            printf("  Est. Outcome    : %s%s (%+.2f%% | Est. $%+.2f if selling all %.4f BTC)" ANSI_RESET "\n",
                   col, tag, pct, total_est, port->asset_balance);
        } else if (port->asset_balance <= 1e-8) {
            printf(ANSI_FG_BRED "  Notice: You currently have 0.0000 BTC available to sell.\n" ANSI_RESET);
        }
    }
    printf("\n");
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

    printf(ANSI_DIM " SCENARIO: " ANSI_RESET ANSI_BOLD "%s%s\n" ANSI_RESET,
           bot_scenario_color(scenario), bot_scenario_to_string(scenario));
    printf(ANSI_DIM " INSIGHT : " ANSI_RESET "%s\n", bot_scenario_hint(scenario));
    chart_render_mini_trend(engine);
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
           " [9] " ANSI_FG_BYELLOW "Trading Academy" ANSI_RESET ANSI_BOLD
           "  [10] " ANSI_FG_BCYAN "Price Chart" ANSI_RESET ANSI_BOLD
           "   [11] " ANSI_FG_BGREEN "My History" ANSI_RESET ANSI_BOLD
           "    [0] Exit\n" ANSI_RESET);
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

    printf(ANSI_BOLD ANSI_FG_BYELLOW "6. REALISTIC MARKET CYCLES (HOW GROWTH MARKETS MOVE IN WAVES)\n" ANSI_RESET);
    printf("   - Real growth assets (like BTC or stock indices) appreciate over time in waves, not a straight line:\n"
           "     * " ANSI_FG_BGREEN "UPTREND" ANSI_RESET "   : Buyers lead the rally, lifting prices to higher highs.\n"
           "     * " ANSI_FG_BYELLOW "PULLBACK" ANSI_RESET "  : Short-term profit-taking dip after a rally (healthy pause / dip-buy zone).\n"
           "     * " ANSI_FG_BYELLOW "SIDEWAYS" ANSI_RESET "  : Price consolidates and builds support before the next wave.\n"
           "     * " ANSI_FG_BRED "DOWNTREND" ANSI_RESET " : Temporary correction where sellers test lower bids.\n"
           "     * " ANSI_FG_BGREEN "BOUNCE" ANSI_RESET "    : Dip buyers step in strongly when price drops below its moving average.\n\n");

    ui_press_enter_to_continue();
}

void ui_show_client_history(const Engine* engine, int filter_mode) {
    if (!engine) return;

    ui_clear_screen();

    int total_count = 0;
    const ClientHistoryEntry* entries = engine_get_client_history(engine, &total_count);

    /* Compute per-category counts */
    int cnt_buy = 0, cnt_sell = 0, cnt_limit = 0, cnt_cancel = 0;
    for (int i = 0; i < total_count; i++) {
        switch (entries[i].event_type) {
            case EVENT_BUY_FILLED:      cnt_buy++; break;
            case EVENT_SELL_FILLED:     cnt_sell++; break;
            case EVENT_LIMIT_PLACED:    cnt_limit++; break;
            case EVENT_ORDER_CANCELLED: cnt_cancel++; break;
        }
    }

    const char* filter_name = "ALL EVENTS";
    if (filter_mode == 2) filter_name = "BUYS & SELLS FILLED";
    else if (filter_mode == 3) filter_name = "LIMIT ORDERS PLACED";
    else if (filter_mode == 4) filter_name = "CANCELLED ORDERS";

    printf(ANSI_BG_DARKGRAY ANSI_FG_BWHITE ANSI_BOLD
           " ===================================================================================================== \n"
           "   C-EXCHANGE PERSONAL ORDER & TRADE HISTORY // FILTER: %-43s  \n"
           " ===================================================================================================== "
           ANSI_RESET "\n", filter_name);

    printf(ANSI_BOLD " SUMMARY: " ANSI_RESET
           ANSI_FG_BGREEN "Buys Filled: %d" ANSI_RESET " | "
           ANSI_FG_BCYAN "Sells Filled: %d" ANSI_RESET " | "
           ANSI_FG_BYELLOW "Limits Placed: %d" ANSI_RESET " | "
           ANSI_FG_BRED "Cancelled: %d" ANSI_RESET " | "
           ANSI_DIM "Log: %s" ANSI_RESET "\n",
           cnt_buy, cnt_sell, cnt_limit, cnt_cancel, PATH_USER_HISTORY);
    printf("-----------------------------------------------------------------------------------------------------\n");
    printf(ANSI_BOLD "  #ID    Time      Order   Action        Type    Price (USD/U)  Qty (BTC)   Total ($)    Realized P&L\n" ANSI_RESET);
    printf("-----------------------------------------------------------------------------------------------------\n");

    int shown = 0;
    const int MAX_ROWS = 20;

    /* Display newest records first */
    for (int i = total_count - 1; i >= 0 && shown < MAX_ROWS; i--) {
        const ClientHistoryEntry* e = &entries[i];

        if (filter_mode == 2 && e->event_type != EVENT_BUY_FILLED && e->event_type != EVENT_SELL_FILLED) continue;
        if (filter_mode == 3 && e->event_type != EVENT_LIMIT_PLACED) continue;
        if (filter_mode == 4 && e->event_type != EVENT_ORDER_CANCELLED) continue;

        char t_str[16];
        struct tm* tm_info = localtime(&e->timestamp);
        if (tm_info) strftime(t_str, sizeof(t_str), "%H:%M:%S", tm_info);
        else snprintf(t_str, sizeof(t_str), "--:--:--");

        const char* action_col = ANSI_FG_WHITE;
        const char* action_txt = "UNKNOWN     ";
        if (e->event_type == EVENT_BUY_FILLED) {
            action_col = ANSI_FG_BGREEN;
            action_txt = "BUY  FILLED ";
        } else if (e->event_type == EVENT_SELL_FILLED) {
            action_col = ANSI_FG_BCYAN;
            action_txt = "SELL FILLED ";
        } else if (e->event_type == EVENT_LIMIT_PLACED) {
            action_col = ANSI_FG_BYELLOW;
            action_txt = (e->side == SIDE_BUY) ? "LIMIT BUY   " : "LIMIT SELL  ";
        } else if (e->event_type == EVENT_ORDER_CANCELLED) {
            action_col = ANSI_FG_BRED;
            action_txt = (e->side == SIDE_BUY) ? "CANCEL BUY  " : "CANCEL SELL ";
        }

        const char* type_txt = (e->order_type == ORDER_LIMIT) ? "LIMIT " : "MARKET";

        printf("  #%04d  %s  #%04d   %s%s" ANSI_RESET "  %s  %12.2f   %9.4f   %10.2f   ",
               e->record_id, t_str, e->order_id,
               action_col, action_txt, type_txt,
               e->price, e->quantity, e->total_usd);

        if (e->event_type == EVENT_SELL_FILLED) {
            const char* pnl_col = (e->realized_pnl >= 0.0) ? ANSI_FG_BGREEN : ANSI_FG_BRED;
            printf("%s$%+.2f" ANSI_RESET "\n", pnl_col, e->realized_pnl);
        } else {
            printf(ANSI_DIM "--" ANSI_RESET "\n");
        }
        shown++;
    }

    if (shown == 0) {
        printf(ANSI_DIM "  (No personal history entries match this filter yet. Place an order to start tracking!)\n" ANSI_RESET);
    } else if (total_count > MAX_ROWS && filter_mode == 1) {
        printf(ANSI_DIM "  ... showing latest %d of %d records (full log saved in %s)\n" ANSI_RESET,
               MAX_ROWS, total_count, PATH_USER_HISTORY);
    }

    printf("-----------------------------------------------------------------------------------------------------\n");
    printf(ANSI_BOLD " [1] All Events   [2] Buys/Sells Filled   [3] Limits Placed   [4] Cancelled   [5] Clear   [0] Back\n" ANSI_RESET);
    printf("=====================================================================================================\n");
}
