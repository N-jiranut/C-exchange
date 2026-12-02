#ifndef BOT_H
#define BOT_H

#include "common.h"
#include "engine.h"

/* Seeds the order book with initial realistic bid/ask liquidity */
void bot_init_market(Engine* engine, double base_price, int depth_levels);

/* Simulates one discrete market tick based on current scenario */
void bot_tick(Engine* engine, MarketScenario scenario);

/* Helper to convert scenario enum to descriptive string */
const char* bot_scenario_to_string(MarketScenario scenario);

/* Helper to get ANSI color for current scenario / market regime */
const char* bot_scenario_color(MarketScenario scenario);

/* Helper to get a short, beginner-friendly explanation of current market phase */
const char* bot_scenario_hint(MarketScenario scenario);

#endif /* BOT_H */
