#include "orderbook.h"

static PriceLevel* price_level_create(double price) {
    PriceLevel* pl = (PriceLevel*)malloc(sizeof(PriceLevel));
    if (!pl) return NULL;
    pl->price = price;
    pl->total_volume = 0.0;
    pl->order_count = 0;
    pl->head = NULL;
    pl->tail = NULL;
    pl->next = NULL;
    pl->prev = NULL;
    return pl;
}

static void price_level_free(PriceLevel* pl) {
    if (!pl) return;
    /* Free all orders attached to this level */
    Order* curr = pl->head;
    while (curr) {
        Order* next = curr->next;
        order_free(curr);
        curr = next;
    }
    free(pl);
}

void orderbook_init(OrderBook* ob) {
    if (!ob) return;
    ob->bids = NULL;
    ob->asks = NULL;
    ob->total_orders = 0;
}

void orderbook_free(OrderBook* ob) {
    if (!ob) return;

    /* Free Bids */
    PriceLevel* pl = ob->bids;
    while (pl) {
        PriceLevel* next = pl->next;
        price_level_free(pl);
        pl = next;
    }
    ob->bids = NULL;

    /* Free Asks */
    pl = ob->asks;
    while (pl) {
        PriceLevel* next = pl->next;
        price_level_free(pl);
        pl = next;
    }
    ob->asks = NULL;
    ob->total_orders = 0;
}

static bool prices_equal(double a, double b) {
    return fabs(a - b) < 1e-4;
}

bool orderbook_add_order(OrderBook* ob, Order* order) {
    if (!ob || !order || order->type != ORDER_LIMIT) {
        return false;
    }

    PriceLevel** root = (order->side == SIDE_BUY) ? &(ob->bids) : &(ob->asks);
    PriceLevel* curr = *root;
    PriceLevel* target_level = NULL;

    /* Traverse to find or locate insertion point */
    while (curr) {
        if (prices_equal(curr->price, order->price)) {
            target_level = curr;
            break;
        }

        if (order->side == SIDE_BUY) {
            /* Bids: Descending order (High to Low) */
            if (order->price > curr->price) {
                break;
            }
        } else {
            /* Asks: Ascending order (Low to High) */
            if (order->price < curr->price) {
                break;
            }
        }
        curr = curr->next;
    }

    /* If price level doesn't exist, create and insert it */
    if (!target_level) {
        target_level = price_level_create(order->price);
        if (!target_level) return false;

        if (curr) {
            /* Insert before curr */
            target_level->next = curr;
            target_level->prev = curr->prev;
            if (curr->prev) {
                curr->prev->next = target_level;
            } else {
                *root = target_level;
            }
            curr->prev = target_level;
        } else {
            /* Append at the end (or list was empty) */
            if (*root == NULL) {
                *root = target_level;
            } else {
                PriceLevel* last = *root;
                while (last->next) last = last->next;
                last->next = target_level;
                target_level->prev = last;
            }
        }
    }

    /* Append order to the tail of target_level (FIFO Queue) */
    order->next = NULL;
    order->prev = target_level->tail;
    if (target_level->tail) {
        target_level->tail->next = order;
    } else {
        target_level->head = order;
    }
    target_level->tail = order;

    target_level->total_volume += order_remaining_qty(order);
    target_level->order_count++;
    ob->total_orders++;

    return true;
}

bool orderbook_remove_order(OrderBook* ob, Order* order) {
    if (!ob || !order) return false;

    PriceLevel** root = (order->side == SIDE_BUY) ? &(ob->bids) : &(ob->asks);
    PriceLevel* curr_level = *root;

    while (curr_level) {
        if (prices_equal(curr_level->price, order->price)) {
            break;
        }
        curr_level = curr_level->next;
    }

    if (!curr_level) return false;

    /* Unlink order from price level FIFO queue */
    if (order->prev) {
        order->prev->next = order->next;
    } else {
        curr_level->head = order->next;
    }

    if (order->next) {
        order->next->prev = order->prev;
    } else {
        curr_level->tail = order->prev;
    }

    order->next = NULL;
    order->prev = NULL;

    curr_level->total_volume -= order_remaining_qty(order);
    if (curr_level->total_volume < 1e-9) curr_level->total_volume = 0.0;
    curr_level->order_count--;
    ob->total_orders--;

    /* If price level is now empty, unlink and free it */
    if (curr_level->head == NULL) {
        if (curr_level->prev) {
            curr_level->prev->next = curr_level->next;
        } else {
            *root = curr_level->next;
        }

        if (curr_level->next) {
            curr_level->next->prev = curr_level->prev;
        }

        free(curr_level);
    }

    return true;
}

Order* orderbook_find_order(const OrderBook* ob, int order_id, OrderSide side) {
    if (!ob) return NULL;
    const PriceLevel* curr_level = (side == SIDE_BUY) ? ob->bids : ob->asks;

    while (curr_level) {
        Order* ord = curr_level->head;
        while (ord) {
            if (ord->id == order_id) return ord;
            ord = ord->next;
        }
        curr_level = curr_level->next;
    }
    return NULL;
}

double orderbook_get_best_bid(const OrderBook* ob) {
    if (!ob || !ob->bids) return 0.0;
    return ob->bids->price;
}

double orderbook_get_best_ask(const OrderBook* ob) {
    if (!ob || !ob->asks) return 0.0;
    return ob->asks->price;
}

double orderbook_get_spread(const OrderBook* ob) {
    double best_bid = orderbook_get_best_bid(ob);
    double best_ask = orderbook_get_best_ask(ob);
    if (best_bid > 0.0 && best_ask > 0.0) {
        return best_ask - best_bid;
    }
    return 0.0;
}

int orderbook_get_level_count(const OrderBook* ob, OrderSide side) {
    if (!ob) return 0;
    int count = 0;
    const PriceLevel* curr = (side == SIDE_BUY) ? ob->bids : ob->asks;
    while (curr) {
        count++;
        curr = curr->next;
    }
    return count;
}
