#ifndef ENGINE_H
#define ENGINE_H

#include "common.h"
#include "order.h"
#include "orderbook.h"
#include "portfolio.h"

#define MAX_TRADE_HISTORY 50

/* Main Simulation & Matching Engine Struct */
typedef struct {
    OrderBook book;
    Portfolio client_portfolio;
    
    Trade trade_history[MAX_TRADE_HISTORY];
    int trade_history_count;
    
    int next_order_id;
    int next_trade_id;
    
    double last_price;
    double session_high;
    double session_low;
    double total_session_volume;
    
    char status_message[256];
} Engine;

/* Initializes the matching engine and sets up default portfolio */
void engine_init(Engine* engine);

/* Frees all resources held by the engine */
void engine_cleanup(Engine* engine);

/* Submits an order into the engine. Matches immediately if crossing the spread.
 * Any unfulfilled quantity of a Limit order is placed into the OrderBook. */
bool engine_submit_order(Engine* engine, int user_id, OrderSide side, OrderType type,
                         double price, double quantity, int* out_order_id);

/* Cancels an active resting limit order by ID */
bool engine_cancel_order(Engine* engine, int order_id, OrderSide side, int user_id);

/* Retrieves the recent trades array (up to count) */
const Trade* engine_get_recent_trades(const Engine* engine, int* out_count);

/* Sets system status notification */
void engine_set_status(Engine* engine, const char* msg);

#endif /* ENGINE_H */
