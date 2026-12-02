#include "common.h"
#include "order.h"
#include "orderbook.h"
#include "portfolio.h"
#include "engine.h"
#include "storage.h"
#include "bot.h"
#include <assert.h>

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            printf(ANSI_FG_BRED "[FAIL] %s:%d: %s\n" ANSI_RESET, __FILE__, __LINE__, msg); \
            return 1; \
        } \
    } while(0)

static int test_order_creation_and_free(void) {
    Order* o = order_create(1, CLIENT_USER_ID, SIDE_BUY, ORDER_LIMIT, 50000.0, 1.5, 0);
    TEST_ASSERT(o != NULL, "Order allocation should succeed");
    TEST_ASSERT(o->id == 1, "Order id matches");
    TEST_ASSERT(o->side == SIDE_BUY, "Order side matches");
    TEST_ASSERT(o->price == 50000.0, "Order price matches");
    TEST_ASSERT(o->quantity == 1.5, "Order quantity matches");
    TEST_ASSERT(order_remaining_qty(o) == 1.5, "Remaining qty is 1.5");
    TEST_ASSERT(!order_is_filled(o), "Order should not be filled yet");

    order_free(o);
    printf(ANSI_FG_BGREEN "[PASS] test_order_creation_and_free\n" ANSI_RESET);
    return 0;
}

static int test_orderbook_fifo_and_price_priority(void) {
    OrderBook ob;
    orderbook_init(&ob);

    /* Add two buy orders at different prices */
    Order* b1 = order_create(1, 10, SIDE_BUY, ORDER_LIMIT, 49000.0, 1.0, 100);
    Order* b2 = order_create(2, 20, SIDE_BUY, ORDER_LIMIT, 50000.0, 2.0, 101);
    Order* b3 = order_create(3, 30, SIDE_BUY, ORDER_LIMIT, 50000.0, 0.5, 102);

    orderbook_add_order(&ob, b1);
    orderbook_add_order(&ob, b2);
    orderbook_add_order(&ob, b3);

    /* Best bid should be 50000.0 */
    TEST_ASSERT(orderbook_get_best_bid(&ob) == 50000.0, "Best bid must be 50000.0");

    /* At 50000.0, FIFO order b2 must be head, b3 must be tail */
    PriceLevel* best_level = ob.bids;
    TEST_ASSERT(best_level->head == b2, "FIFO head should be earlier order b2");
    TEST_ASSERT(best_level->tail == b3, "FIFO tail should be later order b3");
    TEST_ASSERT(fabs(best_level->total_volume - 2.5) < 1e-6, "Total volume at 50000.0 should be 2.5");

    /* Remove b2 */
    orderbook_remove_order(&ob, b2);
    order_free(b2);

    /* Now b3 should be the head */
    TEST_ASSERT(best_level->head == b3, "After removing b2, b3 should be head");
    TEST_ASSERT(fabs(best_level->total_volume - 0.5) < 1e-6, "Volume updated to 0.5");

    /* Remove b3, price level should be deallocated and next level (49000.0) becomes best bid */
    orderbook_remove_order(&ob, b3);
    order_free(b3);

    TEST_ASSERT(orderbook_get_best_bid(&ob) == 49000.0, "Best bid drops to 49000.0");

    orderbook_free(&ob);
    printf(ANSI_FG_BGREEN "[PASS] test_orderbook_fifo_and_price_priority\n" ANSI_RESET);
    return 0;
}

static int test_engine_matching_and_partial_fill(void) {
    Engine engine;
    engine_init(&engine);

    /* Place resting sell limit order: 1.0 BTC @ $50,000 */
    int ask_id = 0;
    bool s1 = engine_submit_order(&engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, 50000.0, 1.0, &ask_id);
    TEST_ASSERT(s1, "Submit resting sell should succeed");
    TEST_ASSERT(orderbook_get_best_ask(&engine.book) == 50000.0, "Best ask is 50000.0");

    /* User places buy limit order for 0.1 BTC @ $50,000 (Partial match, cost: $5,000 <= $10,000 default cash) */
    int buy_id = 0;
    bool s2 = engine_submit_order(&engine, CLIENT_USER_ID, SIDE_BUY, ORDER_LIMIT, 50000.0, 0.1, &buy_id);
    TEST_ASSERT(s2, "Submit client buy should succeed");

    /* Check trade occurred */
    TEST_ASSERT(engine.trade_history_count == 1, "Exactly 1 trade should be recorded");
    TEST_ASSERT(engine.trade_history[0].quantity == 0.1, "Matched quantity is 0.1");
    TEST_ASSERT(engine.trade_history[0].price == 50000.0, "Matched price is 50000.0");

    /* Check client portfolio: spent 0.1 * 50,000 = 5,000 USD; gained 0.1 BTC */
    TEST_ASSERT(fabs(engine.client_portfolio.cash_balance - (DEFAULT_CASH - 5000.0)) < 1e-4, "Cash correctly deducted");
    TEST_ASSERT(fabs(engine.client_portfolio.asset_balance - 0.1) < 1e-4, "Asset correctly credited");
    TEST_ASSERT(fabs(engine.client_portfolio.avg_buy_price - 50000.0) < 1e-4, "Avg entry price is 50000.0");

    /* The resting ask should still have 0.9 BTC remaining */
    PriceLevel* ask_lvl = engine.book.asks;
    TEST_ASSERT(ask_lvl != NULL, "Ask level still exists");
    TEST_ASSERT(fabs(ask_lvl->total_volume - 0.9) < 1e-4, "Ask level has 0.9 BTC remaining");

    engine_cleanup(&engine);
    printf(ANSI_FG_BGREEN "[PASS] test_engine_matching_and_partial_fill\n" ANSI_RESET);
    return 0;
}

static int test_engine_market_order_and_slippage(void) {
    Engine engine;
    engine_init(&engine);

    /* Build multi-level ask ladder:
       0.05 BTC @ $50,000 ($2,500)
       0.05 BTC @ $51,000 ($2,550) */
    engine_submit_order(&engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, 50000.0, 0.05, NULL);
    engine_submit_order(&engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, 51000.0, 0.05, NULL);

    /* User submits Market Buy for 0.08 BTC (Consumes 0.05 @ 50k, 0.03 @ 51k)
       Total cost = (0.05 * 50,000) + (0.03 * 51,000) = 2,500 + 1,530 = 4,030 USD <= 10,000 */
    engine_submit_order(&engine, CLIENT_USER_ID, SIDE_BUY, ORDER_MARKET, 0.0, 0.08, NULL);

    TEST_ASSERT(engine.trade_history_count == 2, "Market order walked book across 2 price levels");
    TEST_ASSERT(fabs(engine.client_portfolio.asset_balance - 0.08) < 1e-4, "Client bought 0.08 BTC");

    double expected_cash = DEFAULT_CASH - 4030.0;
    TEST_ASSERT(fabs(engine.client_portfolio.cash_balance - expected_cash) < 1e-4, "Cash correctly deducted across levels");

    engine_cleanup(&engine);
    printf(ANSI_FG_BGREEN "[PASS] test_engine_market_order_and_slippage\n" ANSI_RESET);
    return 0;
}

static int test_cancellation_and_unlock(void) {
    Engine engine;
    engine_init(&engine);

    /* Client places Buy Limit order away from market: 0.1 BTC @ $40,000 (locks $4,000) */
    int order_id = 0;
    engine_submit_order(&engine, CLIENT_USER_ID, SIDE_BUY, ORDER_LIMIT, 40000.0, 0.1, &order_id);

    TEST_ASSERT(fabs(engine.client_portfolio.locked_cash - 4000.0) < 1e-4, "Funds locked in portfolio");
    TEST_ASSERT(fabs(engine.client_portfolio.cash_balance - (DEFAULT_CASH - 4000.0)) < 1e-4, "Available cash reduced");

    /* Cancel order */
    bool ok = engine_cancel_order(&engine, order_id, SIDE_BUY, CLIENT_USER_ID);
    TEST_ASSERT(ok, "Cancel succeeds");
    TEST_ASSERT(fabs(engine.client_portfolio.locked_cash) < 1e-4, "Locked funds returned");
    TEST_ASSERT(fabs(engine.client_portfolio.cash_balance - DEFAULT_CASH) < 1e-4, "Available cash fully restored");

    engine_cleanup(&engine);
    printf(ANSI_FG_BGREEN "[PASS] test_cancellation_and_unlock\n" ANSI_RESET);
    return 0;
}

static int test_persistence_save_load(void) {
    Portfolio p1;
    portfolio_init(&p1, CLIENT_USER_ID, 12500.50, 0.75);
    p1.realized_pnl = 450.25;
    p1.total_trades = 5;
    p1.winning_trades = 4;

    const char* test_file = "data/test_user.dat";
    bool saved = storage_save_portfolio(&p1, test_file);
    TEST_ASSERT(saved, "Save portfolio should succeed");

    Portfolio p2;
    bool loaded = storage_load_portfolio(&p2, test_file);
    TEST_ASSERT(loaded, "Load portfolio should succeed");

    TEST_ASSERT(p2.cash_balance == p1.cash_balance, "Cash matches");
    TEST_ASSERT(p2.asset_balance == p1.asset_balance, "Asset matches");
    TEST_ASSERT(p2.realized_pnl == p1.realized_pnl, "Realized PnL matches");
    TEST_ASSERT(p2.total_trades == 5, "Total trades matches");
    TEST_ASSERT(p2.winning_trades == 4, "Winning trades matches");

    remove(test_file);
    printf(ANSI_FG_BGREEN "[PASS] test_persistence_save_load\n" ANSI_RESET);
    return 0;
}

static int test_candle_history_and_chart_tracking(void) {
    Engine engine;
    engine_init(&engine);

    int count = 0;
    const Candle* candles = engine_get_candles(&engine, &count);
    TEST_ASSERT(candles != NULL && count == 1, "Initial engine should have 1 baseline candle");
    TEST_ASSERT(fabs(candles[0].close - DEFAULT_PRICE) < 1e-4, "Baseline candle close equals DEFAULT_PRICE");

    /* Start tick #1 and execute two trades at different prices */
    engine_begin_tick_candle(&engine);
    engine_submit_order(&engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, 50200.0, 0.2, NULL);
    engine_submit_order(&engine, BOT_USER_ID, SIDE_BUY, ORDER_MARKET, 0.0, 0.1, NULL);
    engine_submit_order(&engine, BOT_USER_ID, SIDE_BUY, ORDER_LIMIT, 49800.0, 0.2, NULL);
    engine_submit_order(&engine, BOT_USER_ID, SIDE_SELL, ORDER_MARKET, 0.0, 0.1, NULL);

    candles = engine_get_candles(&engine, &count);
    TEST_ASSERT(count == 2, "Candle count should be 2 after 1 tick");
    TEST_ASSERT(candles[1].tick_id == 1, "Second candle tick_id should be 1");
    TEST_ASSERT(fabs(candles[1].high - 50200.0) < 1e-4, "Candle high should track highest trade price");
    TEST_ASSERT(fabs(candles[1].low - 49800.0) < 1e-4, "Candle low should track lowest trade price");
    TEST_ASSERT(fabs(candles[1].close - 49800.0) < 1e-4, "Candle close should track last trade price");
    TEST_ASSERT(fabs(candles[1].volume - 0.2) < 1e-4, "Candle volume should sum trade quantities");

    /* Verify rolling window cap (MAX_CANDLE_HISTORY) */
    for (int i = 0; i < MAX_CANDLE_HISTORY + 15; i++) {
        engine_begin_tick_candle(&engine);
    }
    candles = engine_get_candles(&engine, &count);
    TEST_ASSERT(count == MAX_CANDLE_HISTORY, "Candle count should cap at MAX_CANDLE_HISTORY");
    TEST_ASSERT(candles[count - 1].tick_id == engine.current_tick, "Latest candle matches current_tick");

    engine_cleanup(&engine);
    printf(ANSI_FG_BGREEN "[PASS] test_candle_history_and_chart_tracking\n" ANSI_RESET);
    return 0;
}

static int test_client_history_tracking(void) {
    Engine engine;
    engine_init(&engine);

    /* 1. Place resting Limit Buy -> recorded as EVENT_LIMIT_PLACED */
    int buy_limit_id = 0;
    engine_submit_order(&engine, CLIENT_USER_ID, SIDE_BUY, ORDER_LIMIT, 45000.0, 0.05, &buy_limit_id);

    /* 2. Cancel that Limit Buy -> recorded as EVENT_ORDER_CANCELLED */
    engine_cancel_order(&engine, buy_limit_id, SIDE_BUY, CLIENT_USER_ID);

    /* 3. Bot places ask @ $50,000 for 0.05 BTC, Client buys 0.05 BTC via Market Buy -> EVENT_BUY_FILLED */
    engine_submit_order(&engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, 50000.0, 0.05, NULL);
    engine_submit_order(&engine, CLIENT_USER_ID, SIDE_BUY, ORDER_MARKET, 0.0, 0.05, NULL);

    /* 4. Client places Limit Sell @ $52,000 -> EVENT_LIMIT_PLACED */
    int sell_limit_id = 0;
    engine_submit_order(&engine, CLIENT_USER_ID, SIDE_SELL, ORDER_LIMIT, 52000.0, 0.05, &sell_limit_id);

    /* 5. Bot Market Buy fills Client's Limit Sell -> EVENT_SELL_FILLED with +$100 PnL */
    engine_submit_order(&engine, BOT_USER_ID, SIDE_BUY, ORDER_MARKET, 0.0, 0.05, NULL);

    int hcount = 0;
    const ClientHistoryEntry* hist = engine_get_client_history(&engine, &hcount);
    TEST_ASSERT(hist != NULL && hcount == 5, "Should record all 5 personal client history events");
    TEST_ASSERT(hist[0].event_type == EVENT_LIMIT_PLACED && hist[0].side == SIDE_BUY, "Entry 0 is Limit Buy placed");
    TEST_ASSERT(hist[1].event_type == EVENT_ORDER_CANCELLED && hist[1].order_id == buy_limit_id, "Entry 1 is Cancel Buy");
    TEST_ASSERT(hist[2].event_type == EVENT_BUY_FILLED && fabs(hist[2].price - 50000.0) < 1e-4, "Entry 2 is Buy Filled");
    TEST_ASSERT(hist[3].event_type == EVENT_LIMIT_PLACED && hist[3].side == SIDE_SELL, "Entry 3 is Limit Sell placed");
    TEST_ASSERT(hist[4].event_type == EVENT_SELL_FILLED && fabs(hist[4].realized_pnl - 100.0) < 1e-4, "Entry 4 is Sell Filled with +$100 PnL");

    /* 6. Verify disk persistence reload round-trip */
    const char* test_hist_file = "data/test_history.log";
    storage_clear_log(test_hist_file);
    for (int i = 0; i < hcount; i++) {
        TEST_ASSERT(storage_append_client_history(&hist[i], test_hist_file), "Append history entry should succeed");
    }
    ClientHistoryEntry reloaded[MAX_CLIENT_HISTORY];
    int rcount = storage_load_client_history(reloaded, MAX_CLIENT_HISTORY, test_hist_file);
    TEST_ASSERT(rcount == 5, "Reloaded history count should match 5");
    TEST_ASSERT(reloaded[4].event_type == EVENT_SELL_FILLED && fabs(reloaded[4].realized_pnl - 100.0) < 1e-4,
                "Reloaded Sell Filled PnL matches");
    remove(test_hist_file);

    engine_cleanup(&engine);
    printf(ANSI_FG_BGREEN "[PASS] test_client_history_tracking\n" ANSI_RESET);
    return 0;
}

static int test_realistic_market_growth_and_cycles(void) {
    const int TRIALS = 10;
    const int TICKS = 100;
    double sum_final = 0.0;
    int saw_up = 0, saw_down = 0;

    for (int t = 0; t < TRIALS; t++) {
        srand(2026 + t * 53);
        Engine engine;
        engine_init(&engine);
        bot_init_market(&engine, DEFAULT_PRICE, 7);

        double prev = engine.last_price;
        for (int k = 0; k < TICKS; k++) {
            bot_tick(&engine, SCENARIO_REALISTIC);
            TEST_ASSERT(engine.last_price >= 50.0, "Price should remain positive and bounded");
            if (engine.last_price > prev) saw_up++;
            else if (engine.last_price < prev) saw_down++;
            prev = engine.last_price;
        }

        TEST_ASSERT(strlen(bot_scenario_to_string(SCENARIO_REALISTIC)) > 0, "Scenario string non-empty");
        TEST_ASSERT(strlen(bot_scenario_color(SCENARIO_REALISTIC)) > 0, "Scenario color non-empty");
        TEST_ASSERT(strlen(bot_scenario_hint(SCENARIO_REALISTIC)) > 0, "Scenario hint non-empty");

        sum_final += engine.last_price;
        engine_cleanup(&engine);
    }

    double avg_final = sum_final / TRIALS;
    TEST_ASSERT(avg_final > DEFAULT_PRICE * 1.05, "Realistic market should show healthy long-term appreciation");
    TEST_ASSERT(saw_up > 0 && saw_down > 0, "Realistic market should move in both upward and downward waves");

    printf(ANSI_FG_BGREEN "[PASS] test_realistic_market_growth_and_cycles (Avg 100-tick: $%.2f)\n" ANSI_RESET, avg_final);
    return 0;
}

int main(void) {
    printf(ANSI_BOLD ANSI_FG_BCYAN "=== RUNNING C-EXCHANGE UNIT TEST SUITE ===\n" ANSI_RESET);
    int res = 0;
    res |= test_order_creation_and_free();
    res |= test_orderbook_fifo_and_price_priority();
    res |= test_engine_matching_and_partial_fill();
    res |= test_engine_market_order_and_slippage();
    res |= test_cancellation_and_unlock();
    res |= test_persistence_save_load();
    res |= test_candle_history_and_chart_tracking();
    res |= test_client_history_tracking();
    res |= test_realistic_market_growth_and_cycles();

    if (res == 0) {
        printf(ANSI_BOLD ANSI_FG_BGREEN "ALL TESTS PASSED SUCCESSFULLY! (100%%)\n" ANSI_RESET);
    } else {
        printf(ANSI_BOLD ANSI_FG_BRED "SOME TESTS FAILED!\n" ANSI_RESET);
    }
    return res;
}
