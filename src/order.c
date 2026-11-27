#include "order.h"

Order* order_create(int id, int user_id, OrderSide side, OrderType type,
                     double price, double quantity, time_t timestamp) {
    if (quantity <= 0.0 || (type == ORDER_LIMIT && price <= 0.0)) {
        return NULL;
    }

    Order* order = (Order*)malloc(sizeof(Order));
    if (!order) {
        return NULL;
    }

    order->id = id;
    order->user_id = user_id;
    order->side = side;
    order->type = type;
    order->price = (type == ORDER_LIMIT) ? price : 0.0;
    order->quantity = quantity;
    order->filled_quantity = 0.0;
    order->timestamp = timestamp ? timestamp : time(NULL);
    order->next = NULL;
    order->prev = NULL;

    return order;
}

void order_free(Order* order) {
    if (order) {
        free(order);
    }
}

double order_remaining_qty(const Order* order) {
    if (!order) return 0.0;
    double rem = order->quantity - order->filled_quantity;
    return (rem > 0.0) ? rem : 0.0;
}

bool order_is_filled(const Order* order) {
    if (!order) return true;
    return (order_remaining_qty(order) <= 1e-9);
}
