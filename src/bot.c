#include "bot.h"

/* Internal Dynamic Market Cycle State for SCENARIO_REALISTIC */
typedef enum {
    REGIME_SIDEWAYS = 0,
    REGIME_UPTREND = 1,
    REGIME_DOWNTREND = 2,
    REGIME_PULLBACK = 3,
    REGIME_BOUNCE = 4
} MarketRegime;

static MarketRegime s_regime = REGIME_SIDEWAYS;
static int s_regime_ticks_left = 0;
static double s_ema_price = DEFAULT_PRICE;

static double rand_double(double min, double max) {
    double r = (double)rand() / (double)RAND_MAX;
    return min + r * (max - min);
}

static int rand_int(int min_val, int max_val) {
    if (max_val <= min_val) return min_val;
    return min_val + (rand() % (max_val - min_val + 1));
}

const char* bot_scenario_to_string(MarketScenario scenario) {
    switch (scenario) {
        case SCENARIO_NORMAL:     return "NORMAL (Balanced Random Walk)";
        case SCENARIO_BULL:       return "BULL MARKET (Strong Upward Momentum)";
        case SCENARIO_PANIC_DUMP: return "PANIC DUMP (Heavy Sell-off & Slippage)";
        case SCENARIO_REALISTIC:
            switch (s_regime) {
                case REGIME_UPTREND:   return "REALISTIC [Growth] | UPTREND (Rising)";
                case REGIME_DOWNTREND: return "REALISTIC [Growth] | DOWNTREND (Dip)";
                case REGIME_PULLBACK:  return "REALISTIC [Growth] | PULLBACK (Take-Profit)";
                case REGIME_BOUNCE:    return "REALISTIC [Growth] | BOUNCE (Rebound)";
                default:               return "REALISTIC [Growth] | SIDEWAYS (Resting)";
            }
        default:                  return "UNKNOWN";
    }
}

const char* bot_scenario_color(MarketScenario scenario) {
    switch (scenario) {
        case SCENARIO_BULL:       return ANSI_FG_BGREEN;
        case SCENARIO_PANIC_DUMP: return ANSI_FG_BRED;
        case SCENARIO_NORMAL:     return ANSI_FG_BYELLOW;
        case SCENARIO_REALISTIC:
            switch (s_regime) {
                case REGIME_UPTREND:
                case REGIME_BOUNCE:    return ANSI_FG_BGREEN;
                case REGIME_DOWNTREND: return ANSI_FG_BRED;
                case REGIME_PULLBACK:
                default:               return ANSI_FG_BYELLOW;
            }
        default:                  return ANSI_FG_BWHITE;
    }
}

const char* bot_scenario_hint(MarketScenario scenario) {
    switch (scenario) {
        case SCENARIO_NORMAL:
            return "Balanced 50/50 market - price fluctuates gently without a strong trend.";
        case SCENARIO_BULL:
            return "Strong buyer pressure (85% buys) - price climbs rapidly with thin asks.";
        case SCENARIO_PANIC_DUMP:
            return "Heavy panic selling (85% sells) - rapid price drops and wide slippage.";
        case SCENARIO_REALISTIC:
            switch (s_regime) {
                case REGIME_UPTREND:
                    return "Buyers leading the rally - price trending upward (good for holding / take-profit).";
                case REGIME_BOUNCE:
                    return "Dip buyers stepping in - price rebounding strongly after a pullback.";
                case REGIME_PULLBACK:
                    return "Healthy short-term dip - profit-taking after a rally (potential dip-buy zone).";
                case REGIME_DOWNTREND:
                    return "Short-term correction - sellers active; wait for bounce or set Limit Buy lower.";
                default:
                    return "Sideways consolidation - market resting & building support before next wave.";
            }
        default:
            return "";
    }
}

void bot_init_market(Engine* engine, double base_price, int depth_levels) {
    if (!engine || depth_levels <= 0) return;

    /* Reset realistic market cycle state (start with gentle upward growth wave) */
    s_regime = REGIME_UPTREND;
    s_regime_ticks_left = 4;
    s_ema_price = base_price;

    /* Seed bids (below base_price) and asks (above base_price) */
    double step = base_price * 0.001; /* 0.1% price step */
    for (int i = 1; i <= depth_levels; i++) {
        double bid_price = base_price - (i * step) - rand_double(1.0, 5.0);
        double bid_qty = rand_double(0.10, 0.70);
        engine_submit_order(engine, BOT_USER_ID, SIDE_BUY, ORDER_LIMIT, bid_price, bid_qty, NULL);

        double ask_price = base_price + (i * step) + rand_double(1.0, 5.0);
        double ask_qty = rand_double(0.10, 0.70);
        engine_submit_order(engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, ask_price, ask_qty, NULL);
    }
}

static void bot_prune_excess_levels(Engine* engine) {
    /* Limit depth to 10 levels per side to prevent stale liquidity walls & memory growth */
    const int MAX_LEVELS = 10;

    while (orderbook_get_level_count(&engine->book, SIDE_BUY) > MAX_LEVELS) {
        PriceLevel* curr = engine->book.bids;
        while (curr && curr->next) curr = curr->next;
        if (curr && curr->head && curr->head->user_id == BOT_USER_ID) {
            engine_cancel_order(engine, curr->head->id, SIDE_BUY, BOT_USER_ID);
        } else {
            break;
        }
    }

    while (orderbook_get_level_count(&engine->book, SIDE_SELL) > MAX_LEVELS) {
        PriceLevel* curr = engine->book.asks;
        while (curr && curr->next) curr = curr->next;
        if (curr && curr->head && curr->head->user_id == BOT_USER_ID) {
            engine_cancel_order(engine, curr->head->id, SIDE_SELL, BOT_USER_ID);
        } else {
            break;
        }
    }
}

static void bot_ensure_min_depth(Engine* engine, double anchor_price) {
    double step = anchor_price * 0.0012;
    int bid_lvls = orderbook_get_level_count(&engine->book, SIDE_BUY);
    int ask_lvls = orderbook_get_level_count(&engine->book, SIDE_SELL);

    for (int i = bid_lvls + 1; i <= 4; i++) {
        double p = anchor_price - (i * step);
        if (p < 50.0) p = 50.0;
        engine_submit_order(engine, BOT_USER_ID, SIDE_BUY, ORDER_LIMIT, p, rand_double(0.15, 0.45), NULL);
    }
    for (int i = ask_lvls + 1; i <= 4; i++) {
        double p = anchor_price + (i * step);
        engine_submit_order(engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, p, rand_double(0.15, 0.45), NULL);
    }
}

static void bot_update_realistic_regime(double current_price) {
    if (s_ema_price <= 1.0) s_ema_price = current_price;

    /* Update slow moving average (~14-tick EMA) */
    s_ema_price = (s_ema_price * 0.90) + (current_price * 0.10);
    double dev = (current_price - s_ema_price) / s_ema_price;

    /* Asymmetric overbought/oversold circuit breakers (secular growth bias):
     * - Let rallies run further (+8.0% above EMA) before a brief profit-taking pullback
     * - Catch dips faster (-3.5% below EMA) with strong dip-buying bounces */
    if (dev > 0.080 && s_regime != REGIME_PULLBACK) {
        s_regime = REGIME_PULLBACK;
        s_regime_ticks_left = rand_int(2, 4);
        return;
    }
    if (dev < -0.035 && s_regime != REGIME_BOUNCE) {
        s_regime = REGIME_BOUNCE;
        s_regime_ticks_left = rand_int(4, 7);
        return;
    }

    s_regime_ticks_left--;
    if (s_regime_ticks_left > 0) return;

    /* Pick next realistic growth-market cycle phase (higher highs, higher lows) */
    double r = rand_double(0.0, 1.0);
    if (dev > 0.038) {
        /* Price stretched above recent average -> short healthy pullback or consolidation */
        if (r < 0.50)      { s_regime = REGIME_PULLBACK;  s_regime_ticks_left = rand_int(2, 4); }
        else if (r < 0.80) { s_regime = REGIME_SIDEWAYS;  s_regime_ticks_left = rand_int(2, 4); }
        else               { s_regime = REGIME_UPTREND;   s_regime_ticks_left = rand_int(3, 5); }
    } else if (dev < -0.015) {
        /* Price dipped below recent average -> dip buyers step in strongly */
        if (r < 0.68)      { s_regime = REGIME_BOUNCE;    s_regime_ticks_left = rand_int(4, 6); }
        else if (r < 0.90) { s_regime = REGIME_SIDEWAYS;  s_regime_ticks_left = rand_int(2, 4); }
        else               { s_regime = REGIME_DOWNTREND; s_regime_ticks_left = rand_int(2, 4); }
    } else {
        /* Balanced zone -> favor upward growth waves while preserving natural dips */
        if (s_regime == REGIME_UPTREND) {
            if (r < 0.42)      { s_regime = REGIME_PULLBACK;  s_regime_ticks_left = rand_int(2, 4); }
            else if (r < 0.72) { s_regime = REGIME_SIDEWAYS;  s_regime_ticks_left = rand_int(2, 5); }
            else if (r < 0.88) { s_regime = REGIME_UPTREND;   s_regime_ticks_left = rand_int(4, 7); }
            else               { s_regime = REGIME_DOWNTREND; s_regime_ticks_left = rand_int(3, 5); }
        } else if (s_regime == REGIME_DOWNTREND) {
            if (r < 0.58)      { s_regime = REGIME_BOUNCE;    s_regime_ticks_left = rand_int(4, 7); }
            else if (r < 0.88) { s_regime = REGIME_UPTREND;   s_regime_ticks_left = rand_int(5, 8); }
            else               { s_regime = REGIME_SIDEWAYS;  s_regime_ticks_left = rand_int(2, 4); }
        } else if (s_regime == REGIME_PULLBACK) {
            if (r < 0.58)      { s_regime = REGIME_UPTREND;   s_regime_ticks_left = rand_int(5, 9); }
            else if (r < 0.85) { s_regime = REGIME_SIDEWAYS;  s_regime_ticks_left = rand_int(2, 4); }
            else               { s_regime = REGIME_DOWNTREND; s_regime_ticks_left = rand_int(2, 4); }
        } else {
            /* After REGIME_BOUNCE or REGIME_SIDEWAYS */
            if (r < 0.60)      { s_regime = REGIME_UPTREND;   s_regime_ticks_left = rand_int(5, 10); }
            else if (r < 0.82) { s_regime = REGIME_SIDEWAYS;  s_regime_ticks_left = rand_int(2, 5); }
            else               { s_regime = REGIME_DOWNTREND; s_regime_ticks_left = rand_int(3, 5); }
        }
    }
}

void bot_tick(Engine* engine, MarketScenario scenario) {
    if (!engine) return;

    /* Start a new OHLCV candle for this market tick */
    engine_begin_tick_candle(engine);

    double best_bid = orderbook_get_best_bid(&engine->book);
    double best_ask = orderbook_get_best_ask(&engine->book);

    double mid_price = engine->last_price;
    if (best_bid > 0.0 && best_ask > 0.0) {
        /* If spread is abnormally wide (> 2%), anchor closer to last_price */
        if ((best_ask - best_bid) / mid_price < 0.02) {
            mid_price = (best_bid + best_ask) / 2.0;
        }
    }

    if (scenario == SCENARIO_REALISTIC) {
        bot_update_realistic_regime(mid_price);
    } else {
        /* Keep EMA tracking price even in Bull/Panic so switching to Realistic reacts smoothly */
        s_ema_price = (s_ema_price * 0.90) + (mid_price * 0.10);
    }

    /* Rare Fat-Tail Volatility Shock (Jump-Diffusion):
     * - 1.5% chance: Extreme Black-Swan / Mega Whale Shock (+/- 4.5% to 8.5%)
     * - 3.5% chance: Large Whale Spike / Dump (+/- 2.0% to 4.0%)
     * - 95.0% chance: Regular market movement */
    double shock_roll = rand_double(0.0, 1.0);
    if (shock_roll < 0.05) {
        bool is_extreme = (shock_roll < 0.015);
        double jump_pct = is_extreme ? rand_double(0.045, 0.085)
                                     : rand_double(0.020, 0.040);

        double up_prob = 0.50;
        if (scenario == SCENARIO_BULL) up_prob = 0.90;
        else if (scenario == SCENARIO_PANIC_DUMP) up_prob = 0.10;
        else if (scenario == SCENARIO_REALISTIC) {
            if (s_regime == REGIME_UPTREND || s_regime == REGIME_BOUNCE) up_prob = 0.76;
            else if (s_regime == REGIME_SIDEWAYS) up_prob = 0.64;
            else up_prob = 0.45;
        }

        bool is_up = (rand_double(0.0, 1.0) < up_prob);
        double target_price = mid_price * (is_up ? (1.0 + jump_pct) : (1.0 - jump_pct));
        if (target_price < 100.0) target_price = 100.0;

        /* 1. Whale Market Order sweeps resting liquidity cleanly up to target_price */
        OrderSide whale_side = is_up ? SIDE_BUY : SIDE_SELL;
        double whale_qty = is_extreme ? rand_double(2.5, 5.5) : rand_double(1.2, 2.8);
        engine_submit_order(engine, BOT_USER_ID, whale_side, ORDER_MARKET, 0.0, whale_qty, NULL);

        /* Sweep any remaining stale levels in the shock's path so new quotes don't collide */
        for (int guard = 0; guard < 12; guard++) {
            PriceLevel* opp = is_up ? engine->book.asks : engine->book.bids;
            if (!opp) break;
            if (is_up && opp->price >= target_price) break;
            if (!is_up && opp->price <= target_price) break;
            double sweep_qty = opp->total_volume + 0.01;
            engine_submit_order(engine, BOT_USER_ID, whale_side, ORDER_MARKET, 0.0, sweep_qty, NULL);
        }

        /* 2. Market makers re-anchor fresh liquidity ladder around the new shock price */
        double step = target_price * 0.0012;
        for (int i = 1; i <= 3; i++) {
            double b_price = target_price - (i * step);
            double a_price = target_price + (i * step);
            if (b_price < 50.0) b_price = 50.0;
            engine_submit_order(engine, BOT_USER_ID, SIDE_BUY, ORDER_LIMIT, b_price, rand_double(0.20, 0.60), NULL);
            engine_submit_order(engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, a_price, rand_double(0.20, 0.60), NULL);
        }

        /* 3. Confirming trade at the new shock level so last_price & candle reflect the jump */
        engine_submit_order(engine, BOT_USER_ID, is_up ? SIDE_SELL : SIDE_BUY, ORDER_LIMIT,
                            target_price, rand_double(0.15, 0.45), NULL);
        engine_submit_order(engine, BOT_USER_ID, whale_side, ORDER_MARKET, 0.0,
                            rand_double(0.15, 0.45), NULL);

        /* 4. Prune distant stale bot levels to keep memory bounded */
        bot_prune_excess_levels(engine);

        /* 5. Notify user of the rare market event */
        char msg[256];
        if (is_up) {
            snprintf(msg, sizeof(msg), "%s Rare +%.1f%% surge! Heavy buying swept the book!",
                     is_extreme ? "[MEGA WHALE PUMP]" : "[WHALE BUY SPIKE]", jump_pct * 100.0);
        } else {
            snprintf(msg, sizeof(msg), "%s Rare -%.1f%% drop! Heavy selling swept the book!",
                     is_extreme ? "[FLASH CRASH]" : "[WHALE DUMP]", jump_pct * 100.0);
        }
        engine_set_status(engine, msg);
        return;
    }

    /* Regular Tick Scenario Parameters */
    double drift_factor = 0.0;
    double buy_market_prob = 0.5;
    double order_qty_mult = 1.0;
    double bid_vol = rand_double(0.06, 0.35);
    double ask_vol = rand_double(0.06, 0.35);

    switch (scenario) {
        case SCENARIO_NORMAL:
            drift_factor = rand_double(-0.0055, 0.0055); /* +/- 0.55% lively random walk */
            buy_market_prob = (drift_factor >= 0.0) ? 0.65 : 0.35;
            order_qty_mult = 1.2;
            break;
        case SCENARIO_BULL:
            drift_factor = rand_double(0.004, 0.015);    /* +0.4% to +1.5% */
            buy_market_prob = 0.85;                      /* 85% market buys */
            order_qty_mult = 1.8;
            break;
        case SCENARIO_PANIC_DUMP:
            drift_factor = rand_double(-0.016, -0.004);  /* -0.4% to -1.6% */
            buy_market_prob = 0.15;                      /* 85% market sells */
            order_qty_mult = 2.2;
            break;
        case SCENARIO_REALISTIC:
            switch (s_regime) {
                case REGIME_UPTREND:
                    drift_factor = rand_double(0.0035, 0.0125);  /* +0.35% to +1.25% steady rally */
                    buy_market_prob = 0.82;
                    order_qty_mult = 1.6;
                    bid_vol = rand_double(0.10, 0.40);           /* Stronger bid support */
                    ask_vol = rand_double(0.05, 0.28);
                    break;
                case REGIME_BOUNCE:
                    drift_factor = rand_double(0.0045, 0.0135);  /* Strong dip-buying bounce */
                    buy_market_prob = 0.80;
                    order_qty_mult = 1.7;
                    bid_vol = rand_double(0.10, 0.40);
                    ask_vol = rand_double(0.05, 0.28);
                    break;
                case REGIME_PULLBACK:
                    drift_factor = rand_double(-0.0095, -0.0025);/* Moderate profit-taking dip */
                    buy_market_prob = 0.28;
                    order_qty_mult = 1.4;
                    bid_vol = rand_double(0.07, 0.32);
                    ask_vol = rand_double(0.08, 0.36);
                    break;
                case REGIME_DOWNTREND:
                    drift_factor = rand_double(-0.0095, -0.0020);/* Short-term correction */
                    buy_market_prob = 0.25;
                    order_qty_mult = 1.4;
                    bid_vol = rand_double(0.07, 0.32);
                    ask_vol = rand_double(0.08, 0.36);
                    break;
                default: /* REGIME_SIDEWAYS */
                    drift_factor = rand_double(-0.0035, 0.0050); /* Gentle upward accumulation */
                    buy_market_prob = (drift_factor >= 0.0) ? 0.62 : 0.42;
                    order_qty_mult = 1.1;
                    break;
            }
            break;
    }

    mid_price *= (1.0 + drift_factor);
    if (mid_price < 100.0) mid_price = 100.0;

    /* 1. Keep bot limit sizes moderate so liquidity moves naturally without forming static walls */
    double spread_offset = mid_price * rand_double(0.0004, 0.0016);
    double new_bid_price = mid_price - spread_offset;
    double new_ask_price = mid_price + spread_offset;

    engine_submit_order(engine, BOT_USER_ID, SIDE_BUY, ORDER_LIMIT, new_bid_price, bid_vol, NULL);
    engine_submit_order(engine, BOT_USER_ID, SIDE_SELL, ORDER_LIMIT, new_ask_price, ask_vol, NULL);

    /* 2. Market Taker Order (sized to actually move price along the active wave/trend) */
    double trade_chance = rand_double(0.0, 1.0);
    if (trade_chance < 0.90) {
        double side_roll = rand_double(0.0, 1.0);
        OrderSide taker_side = (side_roll < buy_market_prob) ? SIDE_BUY : SIDE_SELL;
        double market_qty = rand_double(0.12, 0.65) * order_qty_mult;

        engine_submit_order(engine, BOT_USER_ID, taker_side, ORDER_MARKET, 0.0, market_qty, NULL);
    }

    /* 3. Ensure healthy depth around current price & prune distant stale bot levels */
    bot_ensure_min_depth(engine, engine->last_price);
    bot_prune_excess_levels(engine);
    engine_set_status(engine, "Advanced market simulation by 1 tick.");
}
