#ifndef ENGINE_H
#define ENGINE_H

#include "common.h"
#include "order.h"
#include "orderbook.h"
#include "portfolio.h"

#define MAX_TRADE_HISTORY 50
#define MAX_CANDLE_HISTORY 60
#define MAX_CLIENT_HISTORY 100

/* Main Simulation & Matching Engine Struct */
typedef struct {
    OrderBook book;
    Portfolio client_portfolio;
    
    Trade trade_history[MAX_TRADE_HISTORY];
    int trade_history_count;

    Candle candle_history[MAX_CANDLE_HISTORY];
    int candle_count;
    int current_tick;

    ClientHistoryEntry client_history[MAX_CLIENT_HISTORY];
    int client_history_count;
    int next_history_id;
    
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

/* Starts a new OHLCV candle for a new market tick */
void engine_begin_tick_candle(Engine* engine);

/* Retrieves the recorded OHLCV candle history array (up to count) */
const Candle* engine_get_candles(const Engine* engine, int* out_count);

/* Retrieves the client's personal order/trade/cancel history array */
const ClientHistoryEntry* engine_get_client_history(const Engine* engine, int* out_count);

/* Loads saved personal history entries from disk into engine */
void engine_load_client_history(Engine* engine, const char* filepath);

/* Clears personal client history in memory */
void engine_clear_client_history(Engine* engine);

/* Sets system status notification */
void engine_set_status(Engine* engine, const char* msg);

#endif /* ENGINE_H */
