#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include "order.h"

/* Price Level struct representing a specific price point.
 * Orders at this level are ordered as a FIFO Queue (doubly linked list). */
typedef struct PriceLevel {
    double price;
    double total_volume;
    int order_count;
    Order* head;                   /* Earliest order (FIFO priority) */
    Order* tail;                   /* Latest order */
    struct PriceLevel* next;       /* Next price level in book */
    struct PriceLevel* prev;       /* Previous price level in book */
} PriceLevel;

/* Limit Order Book struct containing sorted Price Levels for Bids & Asks */
typedef struct OrderBook {
    PriceLevel* bids;              /* Sorted descending (Highest bid first) */
    PriceLevel* asks;              /* Sorted ascending (Lowest ask first) */
    int total_orders;
} OrderBook;

/* Initializes an OrderBook */
void orderbook_init(OrderBook* ob);

/* Cleans up and frees all PriceLevels and Orders within the OrderBook */
void orderbook_free(OrderBook* ob);

/* Inserts an Order into the OrderBook maintaining price-time priority.
 * Returns true on success, false on error. */
bool orderbook_add_order(OrderBook* ob, Order* order);

/* Removes an Order from the OrderBook. If the price level becomes empty,
 * that PriceLevel is deallocated. Does NOT free the Order memory. */
bool orderbook_remove_order(OrderBook* ob, Order* order);

/* Searches for an order by ID */
Order* orderbook_find_order(const OrderBook* ob, int order_id, OrderSide side);

/* Returns best bid price or 0.0 if empty */
double orderbook_get_best_bid(const OrderBook* ob);

/* Returns best ask price or 0.0 if empty */
double orderbook_get_best_ask(const OrderBook* ob);

/* Returns bid-ask spread or 0.0 if empty */
double orderbook_get_spread(const OrderBook* ob);

/* Returns the number of price levels on a given side */
int orderbook_get_level_count(const OrderBook* ob, OrderSide side);

#endif /* ORDERBOOK_H */
