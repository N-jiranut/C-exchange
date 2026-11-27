#include "tutorial.h"
#include "bot.h"
#include "ui.h"

static void show_banner(const char* title, const char* subtitle) {
    ui_clear_screen();
    printf(ANSI_BG_DARKGRAY ANSI_FG_BWHITE ANSI_BOLD
           " ===================================================================================================== \n"
           "   🎓 C-EXCHANGE TRADING ACADEMY // %-67s\n"
           " ===================================================================================================== "
           ANSI_RESET "\n", title);
    if (subtitle && strlen(subtitle) > 0) {
        printf(ANSI_DIM "   %s\n\n" ANSI_RESET, subtitle);
    } else {
        printf("\n");
    }
}

static void wait_for_user(const char* prompt) {
    if (prompt) {
        printf("\n" ANSI_BOLD ANSI_FG_BYELLOW "%s" ANSI_RESET, prompt);
    }
    printf(ANSI_DIM " (Press [ENTER] to proceed...)" ANSI_RESET);
    fflush(stdout);
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* ========================================================================= */
/* LESSON 1: Market Basics & First Market Order                              */
/* ========================================================================= */
static void run_lesson_1(Engine* engine) {
    show_banner("LESSON 1: MARKET BASICS & FIRST MARKET ORDER",
                "Learn how Bid, Ask, Spread, and instant Market Buys work.");

    printf(ANSI_BOLD ANSI_FG_BYELLOW "1. Key Concepts:\n" ANSI_RESET);
    printf("   * " ANSI_FG_BRED "ASK (Red):" ANSI_RESET " The lowest price sellers in the market are willing to accept.\n"
           "   * " ANSI_FG_BGREEN "BID (Green):" ANSI_RESET " The highest price buyers are willing to pay.\n"
           "   * " ANSI_FG_BCYAN "SPREAD:" ANSI_RESET " The gap between Best Ask and Best Bid (Best Ask - Best Bid).\n"
           "   * " ANSI_BOLD "MARKET ORDER:" ANSI_RESET " An order to buy/sell immediately at whatever price is available.\n"
           "     You are a " ANSI_BOLD ANSI_FG_BYELLOW "'TAKER'" ANSI_RESET " because you take away existing liquidity from the book.\n\n");

    wait_for_user("Ready to inspect the current market?");

    ui_render_dashboard(engine, SCENARIO_NORMAL);

    printf("\n" ANSI_BG_GREEN ANSI_FG_BWHITE ANSI_BOLD " [MISSION 1/5] " ANSI_RESET
           ANSI_BOLD " Buy 0.05 BTC using a MARKET ORDER!\n" ANSI_RESET);
    printf(" Notice the Best Ask price on the left side of the dashboard.\n");

    int confirm = ui_get_int(" Send Market Buy for 0.05 BTC now? [1: YES, 2: CANCEL]: ", 1, 2);
    if (confirm == 1) {
        int order_id = 0;
        engine_submit_order(engine, CLIENT_USER_ID, SIDE_BUY, ORDER_MARKET, 0.0, 0.05, &order_id);
    }

    ui_render_dashboard(engine, SCENARIO_NORMAL);

    printf(ANSI_BOLD ANSI_FG_BGREEN "\n 🎉 MISSION 1 COMPLETED!\n" ANSI_RESET);
    printf(" What just happened?\n"
           "  1. Look at the right column (" ANSI_BOLD "RECENT MATCHED TRADES" ANSI_RESET "): Your trade matched immediately!\n"
           "  2. Look at " ANSI_BOLD "PORTFOLIO" ANSI_RESET ": Your Cash decreased and your BTC balance is now +0.0500 BTC!\n"
           "  3. You paid the Best Ask price without having to wait in line.\n");

    wait_for_user("Great job! Let's move to Lesson 2.");
}

/* ========================================================================= */
/* LESSON 2: Limit Orders & Price-Time Priority                              */
/* ========================================================================= */
static void run_lesson_2(Engine* engine) {
    show_banner("LESSON 2: LIMIT ORDERS & QUEUING (BECOMING A MAKER)",
                "Learn how to name your own price and understand fund locking.");

    printf(ANSI_BOLD ANSI_FG_BYELLOW "1. Key Concepts:\n" ANSI_RESET);
    printf("   * Why pay the current market price if you believe the price will drop?\n"
           "   * " ANSI_BOLD "LIMIT ORDER:" ANSI_RESET " You specify the EXACT maximum price you are willing to pay.\n"
           "   * " ANSI_BOLD ANSI_FG_BCYAN "MAKER:" ANSI_RESET " Because your price is lower than existing sellers,\n"
           "     your order rests in the Limit Order Book, adding new liquidity to the market.\n"
           "   * " ANSI_BOLD "FIFO QUEUE:" ANSI_RESET " Orders at the same price level form a queue.\n"
           "     Whoever arrives first gets matched first (Price-Time Priority)!\n\n");

    wait_for_user("Ready to place a Limit Order?");

    ui_render_dashboard(engine, SCENARIO_NORMAL);

    double current_bid = orderbook_get_best_bid(&engine->book);
    double target_price = (current_bid > 1000.0) ? (current_bid - 500.0) : 48000.0;

    printf("\n" ANSI_BG_GREEN ANSI_FG_BWHITE ANSI_BOLD " [MISSION 2/5] " ANSI_RESET
           ANSI_BOLD " Place a LIMIT BUY for 0.05 BTC at $%.2f (below market)!\n" ANSI_RESET, target_price);

    int confirm = ui_get_int(" Place this Limit Order now? [1: YES, 2: CANCEL]: ", 1, 2);
    int placed_id = 0;
    if (confirm == 1) {
        engine_submit_order(engine, CLIENT_USER_ID, SIDE_BUY, ORDER_LIMIT, target_price, 0.05, &placed_id);
    }

    ui_render_dashboard(engine, SCENARIO_NORMAL);

    printf(ANSI_BOLD ANSI_FG_BGREEN "\n 🎉 MISSION 2 COMPLETED!\n" ANSI_RESET);
    printf(" What just happened?\n"
           "  1. Look at " ANSI_BOLD "LOCKED CASH" ANSI_RESET ": Exactly $%.2f was reserved from your Cash.\n"
           "     The exchange locks your funds so you cannot accidentally double-spend them.\n"
           "  2. Look at " ANSI_BOLD "--- YOUR ACTIVE RESTING ORDERS ---" ANSI_RESET ":\n"
           "     Order #%04d is sitting inside the Order Book, waiting for a seller to meet your price!\n",
           target_price * 0.05, placed_id);

    printf("\n Now let's practice cancelling an order to recover our locked cash:\n");
    int cancel_confirm = ui_get_int(" Cancel Order now? [1: YES, 2: SKIP]: ", 1, 2);
    if (cancel_confirm == 1) {
        engine_cancel_order(engine, placed_id, SIDE_BUY, CLIENT_USER_ID);
        ui_render_dashboard(engine, SCENARIO_NORMAL);
        printf(ANSI_BOLD ANSI_FG_BGREEN " Order cancelled! Locked funds returned to Available Cash immediately.\n" ANSI_RESET);
    }

    wait_for_user("Awesome! Next, let's learn about Slippage.");
}

/* ========================================================================= */
/* LESSON 3: Order Book Depth & Slippage                                     */
/* ========================================================================= */
static void run_lesson_3(Engine* engine) {
    show_banner("LESSON 3: ORDER BOOK DEPTH & SLIPPAGE",
                "Understand why large orders can get worse prices than expected.");

    printf(ANSI_BOLD ANSI_FG_BYELLOW "1. Key Concepts:\n" ANSI_RESET);
    printf("   * " ANSI_BOLD "ORDER BOOK DEPTH:" ANSI_RESET " Each price step only has a limited amount of coins.\n"
           "     For example, the Best Ask might only offer 0.03 BTC.\n"
           "   * " ANSI_BOLD ANSI_FG_BRED "SLIPPAGE:" ANSI_RESET " If you send a Market Buy for 0.10 BTC,\n"
           "     the engine fills 0.03 at the Best Ask, then 'walks the book' to the next higher price,\n"
           "     and the next! Your average fill price ends up HIGHER than the initial quote.\n\n");

    wait_for_user("Ready to experience Slippage first-hand?");

    ui_render_dashboard(engine, SCENARIO_NORMAL);

    printf("\n" ANSI_BG_GREEN ANSI_FG_BWHITE ANSI_BOLD " [MISSION 3/5] " ANSI_RESET
           ANSI_BOLD " Place a LARGE Market Buy (0.12 BTC) to walk through multiple price levels!\n" ANSI_RESET);

    int confirm = ui_get_int(" Execute large Market Buy for 0.12 BTC? [1: YES, 2: CANCEL]: ", 1, 2);
    if (confirm == 1) {
        int order_id = 0;
        engine_submit_order(engine, CLIENT_USER_ID, SIDE_BUY, ORDER_MARKET, 0.0, 0.12, &order_id);
    }

    ui_render_dashboard(engine, SCENARIO_NORMAL);

    printf(ANSI_BOLD ANSI_FG_BGREEN "\n 🎉 MISSION 3 COMPLETED!\n" ANSI_RESET);
    printf(" What just happened?\n"
           "  1. Look at " ANSI_BOLD "RECENT MATCHED TRADES" ANSI_RESET ": Multiple trades were created for this one order!\n"
           "  2. Look at " ANSI_BOLD "Avg Entry" ANSI_RESET ": Your average purchase price reflects the blended cost across levels.\n"
           "  3. In real trading, institutional traders slice large orders (TWAP/VWAP) to avoid this penalty.\n");

    wait_for_user("Understood! Let's learn how to take profit next.");
}

/* ========================================================================= */
/* LESSON 4: Taking Profit & Calculating Return                              */
/* ========================================================================= */
static void run_lesson_4(Engine* engine) {
    show_banner("LESSON 4: TAKING PROFIT (REALIZED VS UNREALIZED P&L)",
                "Learn the difference between paper gains and locked-in bank profit.");

    printf(ANSI_BOLD ANSI_FG_BYELLOW "1. Key Concepts:\n" ANSI_RESET);
    printf("   * " ANSI_FG_BCYAN "UNREALIZED P&L (Paper Profit):" ANSI_RESET "\n"
           "     Calculated as: (Current Market Price - Avg Entry Price) * Total BTC Held.\n"
           "     It fluctuates with the market and is NOT guaranteed until you sell.\n"
           "   * " ANSI_FG_BGREEN "REALIZED P&L (Locked Profit):" ANSI_RESET "\n"
           "     The actual USD cash added into your wallet after closing the position!\n\n");

    wait_for_user("Let's simulate market appreciation (Bull Run)!");

    /* Simulate a small bull momentum to create profit */
    for (int i = 0; i < 4; i++) {
        bot_tick(engine, SCENARIO_BULL);
    }

    ui_render_dashboard(engine, SCENARIO_BULL);

    double unrealized = portfolio_get_unrealized_pnl(&engine->client_portfolio, engine->last_price);
    printf("\n The market climbed! Your current Unrealized P&L is: " ANSI_BOLD ANSI_FG_BGREEN "$%+.2f" ANSI_RESET "\n", unrealized);

    printf("\n" ANSI_BG_GREEN ANSI_FG_BWHITE ANSI_BOLD " [MISSION 4/5] " ANSI_RESET
           ANSI_BOLD " Lock in your profit! Sell all your BTC using a MARKET SELL.\n" ANSI_RESET);

    double btc_to_sell = engine->client_portfolio.asset_balance;
    int confirm = ui_get_int(" Market Sell your entire BTC balance now? [1: YES, 2: CANCEL]: ", 1, 2);
    if (confirm == 1 && btc_to_sell > 0.0) {
        int order_id = 0;
        engine_submit_order(engine, CLIENT_USER_ID, SIDE_SELL, ORDER_MARKET, 0.0, btc_to_sell, &order_id);
    }

    ui_render_dashboard(engine, SCENARIO_NORMAL);

    printf(ANSI_BOLD ANSI_FG_BGREEN "\n 🎉 MISSION 4 COMPLETED!\n" ANSI_RESET);
    printf(" What just happened?\n"
           "  1. Look at " ANSI_BOLD "Realized P&L" ANSI_RESET ": It is now a locked-in profit in green!\n"
           "  2. Look at " ANSI_BOLD "Win Rate" ANSI_RESET ": 100.0%% (1 winning trade out of 1 completed round-trip).\n"
           "  3. Your Cash balance is now higher than your initial starting balance!\n");

    wait_for_user("Outstanding! Final lesson: Surviving a Market Crash.");
}

/* ========================================================================= */
/* LESSON 5: Market Psychology & Surviving Panic Dumps                       */
/* ========================================================================= */
static void run_lesson_5(Engine* engine) {
    show_banner("LESSON 5: MARKET PSYCHOLOGY & PANIC DUMP SURVIVAL",
                "Learn how market sell-offs work and the importance of risk management.");

    printf(ANSI_BOLD ANSI_FG_BYELLOW "1. Key Concepts:\n" ANSI_RESET);
    printf("   * In a " ANSI_BOLD ANSI_FG_BRED "PANIC DUMP" ANSI_RESET ", fear causes participants to dump Market Sells simultaneously.\n"
           "   * Available buyers (Bids) get consumed rapidly.\n"
           "   * Spreads widen drastically, and market depth thins out.\n"
           "   * Rule #1 of trading: " ANSI_BOLD "Never risk money you cannot afford to lose, and understand your liquidity!" ANSI_RESET "\n\n");

    wait_for_user("Ready to simulate a Panic Dump?");

    printf(ANSI_BOLD ANSI_FG_BRED "\n Simulating severe market panic (5 rapid dump ticks)...\n" ANSI_RESET);
    for (int i = 0; i < 5; i++) {
        bot_tick(engine, SCENARIO_PANIC_DUMP);
    }

    ui_render_dashboard(engine, SCENARIO_PANIC_DUMP);

    printf("\n" ANSI_BG_GREEN ANSI_FG_BWHITE ANSI_BOLD " [MISSION 5/5] " ANSI_RESET
           ANSI_BOLD " Observe how the Order Book behaved during the crash:\n" ANSI_RESET);
    printf("  1. The Spread widened because market makers backed away.\n"
           "  2. Selling into a panic dump with Market Orders causes devastating slippage.\n"
           "  3. Because you cashed out in Lesson 4, your capital remained 100%% safe in USD cash!\n");

    wait_for_user("Ready for your Graduation Certificate?");
}

/* ========================================================================= */
/* GRADUATION CEREMONY                                                       */
/* ========================================================================= */
static void show_graduation(const Engine* engine) {
    ui_clear_screen();
    double equity = portfolio_get_total_equity(&engine->client_portfolio, engine->last_price);
    double realized = engine->client_portfolio.realized_pnl;

    printf(ANSI_BOLD ANSI_FG_BYELLOW
           "\n"
           "   ***************************************************************************************** \n"
           "   *                                                                                       * \n"
           "   *            🎓  C-EXCHANGE TRADING ACADEMY GRADUATION CERTIFICATE  🎓                   * \n"
           "   *                                                                                       * \n"
           "   *     This certifies that the User has successfully completed all 5 core modules:       * \n"
           "   *                                                                                       * \n"
           "   *       [v] Lesson 1: Market Mechanics, Bid/Ask & Market Orders (Taker)                 * \n"
           "   *       [v] Lesson 2: Limit Orders, Price-Time Priority & FIFO Queues (Maker)           * \n"
           "   *       [v] Lesson 3: Order Book Depth & Multi-Level Slippage                           * \n"
           "   *       [v] Lesson 4: Position Sizing, Realized P&L & Profit Realization                * \n"
           "   *       [v] Lesson 5: Market Psychology & Panic Liquidity Management                    * \n"
           "   *                                                                                       * \n"
           "   *     FINAL SANDBOX EQUITY: $" ANSI_FG_BGREEN "%-10.2f" ANSI_FG_BYELLOW " USD                                      * \n"
           "   *     REALIZED GAINS      : $" ANSI_FG_BGREEN "%-+9.2f" ANSI_FG_BYELLOW " USD                                      * \n"
           "   *                                                                                       * \n"
           "   *     You are now fully equipped to explore the live C-Exchange Simulator!              * \n"
           "   *                                                                                       * \n"
           "   ***************************************************************************************** \n"
           ANSI_RESET "\n\n",
           equity, realized);

    ui_press_enter_to_continue();
}

void tutorial_start(void) {
    /* Initialize an isolated sandbox engine dedicated to the tutorial */
    Engine tut_engine;
    engine_init(&tut_engine);
    bot_init_market(&tut_engine, DEFAULT_PRICE, 7);

    run_lesson_1(&tut_engine);
    run_lesson_2(&tut_engine);
    run_lesson_3(&tut_engine);
    run_lesson_4(&tut_engine);
    run_lesson_5(&tut_engine);

    show_graduation(&tut_engine);

    /* Clean up sandbox engine (Zero Memory Leak) */
    engine_cleanup(&tut_engine);
}
