#include "bot.h"

static double rand_double(double min, double max) {
    double r = (double)rand() / (double)RAND_MAX;
    return min + r * (max - min);
}

const char* bot_scenario_to_string(MarketScenario scenario) {
    switch (scenario) {
        case SCENARIO_NORMAL:     return "NORMAL (Balanced Random Walk)";
        case SCENARIO_BULL:       return "BULL MARKET (Upward Momentum & Heavy Buys)";
        case SCENARIO_PANIC_DUMP: return "PANIC DUMP (High Slippage & Heavy Sells)";
        default:                  return "UNKNOWN";
    }
}

void bot_init_market(Engine* engine, double base_price, int depth_levels) {
    if (!engine || depth_levels <= 0) return;

    /* Clean out any existing bot orders */
    /* Seed bids (below base_price) */
    double step = base_price * 0.001; /* 0.1% price step */
    for (int i = 1; i <= depth_levels; i++) {
        double bid_price = base_price - (i * step) - rand_double(1.0, 5.0);
        double bid_qty = rand_double(0.1, 1.2);
        engine_submit_order(engine, BOT_USER_ID, SIDE_BUY, ORDER_LIMIT, bid_price, bid_qty, NULL);

        double ask_price = base_price + (i * step) + rand_double(1.0, 5.0);
        double ask_qty = rand_double(0.1, 1.2);
        engine_submit_order(engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, ask_price, ask_qty, NULL);
    }
}

static void bot_prune_excess_levels(Engine* engine) {
    /* Limit depth to 15 levels to prevent unbounded memory growth */
    const int MAX_LEVELS = 12;

    int bid_levels = orderbook_get_level_count(&engine->book, SIDE_BUY);
    if (bid_levels > MAX_LEVELS) {
        /* Find and cancel the deepest (lowest price) bot order */
        PriceLevel* curr = engine->book.bids;
        while (curr && curr->next) curr = curr->next;
        if (curr && curr->head && curr->head->user_id == BOT_USER_ID) {
            engine_cancel_order(engine, curr->head->id, SIDE_BUY, BOT_USER_ID);
        }
    }

    int ask_levels = orderbook_get_level_count(&engine->book, SIDE_SELL);
    if (ask_levels > MAX_LEVELS) {
        /* Find and cancel deepest (highest price) bot order */
        PriceLevel* curr = engine->book.asks;
        while (curr && curr->next) curr = curr->next;
        if (curr && curr->head && curr->head->user_id == BOT_USER_ID) {
            engine_cancel_order(engine, curr->head->id, SIDE_SELL, BOT_USER_ID);
        }
    }
}

void bot_tick(Engine* engine, MarketScenario scenario) {
    if (!engine) return;

    double best_bid = orderbook_get_best_bid(&engine->book);
    double best_ask = orderbook_get_best_ask(&engine->book);

    double mid_price = engine->last_price;
    if (best_bid > 0.0 && best_ask > 0.0) {
        mid_price = (best_bid + best_ask) / 2.0;
    }

    /* Scenario behavior parameters */
    double drift_factor = 0.0;
    double buy_market_prob = 0.5;
    double order_qty_mult = 1.0;

    switch (scenario) {
        case SCENARIO_NORMAL:
            drift_factor = rand_double(-0.002, 0.002); /* +/- 0.2% */
            buy_market_prob = 0.50;
            order_qty_mult = 1.0;
            break;
        case SCENARIO_BULL:
            drift_factor = rand_double(0.003, 0.012);   /* +0.3% to +1.2% */
            buy_market_prob = 0.85;                     /* 85% market buys */
            order_qty_mult = 1.8;
            break;
        case SCENARIO_PANIC_DUMP:
            drift_factor = rand_double(-0.015, -0.004); /* -0.4% to -1.5% */
            buy_market_prob = 0.15;                     /* 85% market sells */
            order_qty_mult = 2.2;
            break;
    }

    mid_price *= (1.0 + drift_factor);
    if (mid_price < 100.0) mid_price = 100.0;

    /* 1. Market Maker Limit Orders (maintain liquidity ladder) */
    double spread_offset = mid_price * rand_double(0.0005, 0.002);
    double new_bid_price = mid_price - spread_offset;
    double new_ask_price = mid_price + spread_offset;

    double bid_vol = rand_double(0.05, 0.60) * order_qty_mult;
    double ask_vol = rand_double(0.05, 0.60) * order_qty_mult;

    engine_submit_order(engine, BOT_USER_ID, SIDE_BUY, ORDER_LIMIT, new_bid_price, bid_vol, NULL);
    engine_submit_order(engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, new_ask_price, ask_vol, NULL);

    /* 2. Occasional Retail/Institutional Market Order (triggers trades) */
    double trade_chance = rand_double(0.0, 1.0);
    if (trade_chance < 0.75) {
        double side_roll = rand_double(0.0, 1.0);
        OrderSide taker_side = (side_roll < buy_market_prob) ? SIDE_BUY : SIDE_SELL;
        double market_qty = rand_double(0.02, 0.35) * order_qty_mult;

        engine_submit_order(engine, BOT_USER_ID, taker_side, ORDER_MARKET, 0.0, market_qty, NULL);
    }

    /* 3. Keep book bounded */
    bot_prune_excess_levels(engine);
}
