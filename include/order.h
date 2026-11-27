#ifndef ORDER_H
#define ORDER_H

#include "common.h"

/* Individual Order Struct */
typedef struct Order {
    int id;                     /* Unique Order ID */
    int user_id;                /* Owner ID (CLIENT_USER_ID or BOT_USER_ID) */
    OrderSide side;             /* SIDE_BUY or SIDE_SELL */
    OrderType type;             /* ORDER_LIMIT or ORDER_MARKET */
    double price;               /* Limit price */
    double quantity;            /* Total requested volume */
    double filled_quantity;     /* Amount matched so far */
    time_t timestamp;           /* Order entry time */
    
    /* Doubly linked list pointers within a PriceLevel FIFO queue */
    struct Order* next;
    struct Order* prev;
} Order;

/* Creates a new Order instance on the heap */
Order* order_create(int id, int user_id, OrderSide side, OrderType type,
                     double price, double quantity, time_t timestamp);

/* Frees memory allocated for an Order */
void order_free(Order* order);

/* Remaining unfilled volume for an order */
double order_remaining_qty(const Order* order);

/* Checks if order is completely filled */
bool order_is_filled(const Order* order);

#endif /* ORDER_H */
