#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <math.h>

/* ANSI Escape Codes for Bloomberg-style Terminal UI */
#define ANSI_RESET        "\033[0m"
#define ANSI_BOLD         "\033[1m"
#define ANSI_DIM          "\033[2m"
#define ANSI_UNDERLINE    "\033[4m"

/* Standard Colors */
#define ANSI_FG_BLACK     "\033[30m"
#define ANSI_FG_RED       "\033[31m"
#define ANSI_FG_GREEN     "\033[32m"
#define ANSI_FG_YELLOW    "\033[33m"
#define ANSI_FG_BLUE      "\033[34m"
#define ANSI_FG_MAGENTA   "\033[35m"
#define ANSI_FG_CYAN      "\033[36m"
#define ANSI_FG_WHITE     "\033[37m"

/* Bright Colors */
#define ANSI_FG_BRED      "\033[91m"
#define ANSI_FG_BGREEN    "\033[92m"
#define ANSI_FG_BYELLOW   "\033[93m"
#define ANSI_FG_BBLUE     "\033[94m"
#define ANSI_FG_BMAGENTA  "\033[95m"
#define ANSI_FG_BCYAN     "\033[96m"
#define ANSI_FG_BWHITE    "\033[97m"

/* Backgrounds */
#define ANSI_BG_RED       "\033[41m"
#define ANSI_BG_GREEN     "\033[42m"
#define ANSI_BG_BLUE      "\033[44m"
#define ANSI_BG_DARKGRAY  "\033[100m"

/* Screen Control */
#define ANSI_CLEAR_SCREEN "\033[2J\033[H"

/* System Constants */
#define ASSET_SYMBOL      "BTC/USD"
#define CLIENT_USER_ID    1
#define BOT_USER_ID       999
#define DEFAULT_CASH      10000.0   /* USD */
#define DEFAULT_ASSET     0.0       /* BTC */
#define DEFAULT_PRICE     50000.0   /* Initial base price */

#define PATH_USER_DATA    "data/users.dat"
#define PATH_TRADE_LOG    "data/transactions.log"
#define PATH_USER_HISTORY "data/user_history.log"

/* Order Enums */
typedef enum {
    SIDE_BUY = 0,
    SIDE_SELL = 1
} OrderSide;

typedef enum {
    ORDER_LIMIT = 0,
    ORDER_MARKET = 1
} OrderType;

/* Market Simulation Scenarios */
typedef enum {
    SCENARIO_NORMAL = 0,
    SCENARIO_BULL = 1,
    SCENARIO_PANIC_DUMP = 2,
    SCENARIO_REALISTIC = 3
} MarketScenario;

/* Trade Record Struct */
typedef struct {
    int trade_id;
    int maker_order_id;
    int taker_order_id;
    int buyer_user_id;
    int seller_user_id;
    OrderSide taker_side;    /* Was taker buying or selling? */
    double price;
    double quantity;
    time_t timestamp;
} Trade;

/* OHLCV Candle Struct for Price Charting (1 Candle per Market Tick) */
typedef struct {
    int tick_id;
    double open;
    double high;
    double low;
    double close;
    double volume;
} Candle;

/* Personal Client Order & Trade History Event Types */
typedef enum {
    EVENT_BUY_FILLED = 0,
    EVENT_SELL_FILLED = 1,
    EVENT_LIMIT_PLACED = 2,
    EVENT_ORDER_CANCELLED = 3
} HistoryEventType;

/* Personal Client Activity Record */
typedef struct {
    int record_id;
    int order_id;
    HistoryEventType event_type;
    OrderSide side;
    OrderType order_type;
    double price;
    double quantity;
    double total_usd;
    double realized_pnl;
    time_t timestamp;
} ClientHistoryEntry;

#endif /* COMMON_H */
