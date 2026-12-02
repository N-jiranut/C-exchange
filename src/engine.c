#include "engine.h"
#include "storage.h"

void engine_init(Engine* engine) {
    if (!engine) return;

    orderbook_init(&engine->book);
    portfolio_init(&engine->client_portfolio, CLIENT_USER_ID, DEFAULT_CASH, DEFAULT_ASSET);

    engine->trade_history_count = 0;
    engine->candle_count = 1;
    engine->current_tick = 0;
    engine->candle_history[0].tick_id = 0;
    engine->candle_history[0].open = DEFAULT_PRICE;
    engine->candle_history[0].high = DEFAULT_PRICE;
    engine->candle_history[0].low = DEFAULT_PRICE;
    engine->candle_history[0].close = DEFAULT_PRICE;
    engine->candle_history[0].volume = 0.0;

    engine->client_history_count = 0;
    engine->next_history_id = 1;

    engine->next_order_id = 1;
    engine->next_trade_id = 1;

    engine->last_price = DEFAULT_PRICE;
    engine->session_high = DEFAULT_PRICE;
    engine->session_low = DEFAULT_PRICE;
    engine->total_session_volume = 0.0;

    snprintf(engine->status_message, sizeof(engine->status_message), "Engine initialized successfully.");
}

void engine_cleanup(Engine* engine) {
    if (!engine) return;
    orderbook_free(&engine->book);
}

void engine_set_status(Engine* engine, const char* msg) {
    if (!engine || !msg) return;
    snprintf(engine->status_message, sizeof(engine->status_message), "%s", msg);
}

static void engine_record_trade(Engine* engine, const Trade* trade) {
    if (engine->trade_history_count < MAX_TRADE_HISTORY) {
        engine->trade_history[engine->trade_history_count++] = *trade;
    } else {
        /* Shift array left and place at end */
        for (int i = 0; i < MAX_TRADE_HISTORY - 1; i++) {
            engine->trade_history[i] = engine->trade_history[i + 1];
        }
        engine->trade_history[MAX_TRADE_HISTORY - 1] = *trade;
    }

    /* Append to persistent transaction log */
    storage_append_trade(trade, PATH_TRADE_LOG);
}

static void engine_record_client_history(Engine* engine, int order_id, HistoryEventType event_type,
                                         OrderSide side, OrderType order_type,
                                         double price, double quantity, double realized_pnl) {
    if (!engine) return;

    ClientHistoryEntry entry;
    entry.record_id = engine->next_history_id++;
    entry.order_id = order_id;
    entry.event_type = event_type;
    entry.side = side;
    entry.order_type = order_type;
    entry.price = price;
    entry.quantity = quantity;
    entry.total_usd = price * quantity;
    entry.realized_pnl = realized_pnl;
    entry.timestamp = time(NULL);

    if (engine->client_history_count < MAX_CLIENT_HISTORY) {
        engine->client_history[engine->client_history_count++] = entry;
    } else {
        for (int i = 0; i < MAX_CLIENT_HISTORY - 1; i++) {
            engine->client_history[i] = engine->client_history[i + 1];
        }
        engine->client_history[MAX_CLIENT_HISTORY - 1] = entry;
    }

    storage_append_client_history(&entry, PATH_USER_HISTORY);
}

bool engine_submit_order(Engine* engine, int user_id, OrderSide side, OrderType type,
                         double price, double quantity, int* out_order_id) {
    if (!engine || quantity <= 1e-8) {
        if (engine) engine_set_status(engine, "Error: Invalid quantity.");
        return false;
    }

    if (type == ORDER_LIMIT && price <= 0.0) {
        engine_set_status(engine, "Error: Invalid limit price.");
        return false;
    }

    /* Client Pre-trade Risk Validation */
    if (user_id == CLIENT_USER_ID) {
        if (side == SIDE_BUY) {
            if (type == ORDER_LIMIT) {
                if (!portfolio_can_afford_buy(&engine->client_portfolio, price, quantity)) {
                    engine_set_status(engine, "Error: Insufficient USD cash balance for Limit Buy.");
                    return false;
                }
            } else {
                /* Market Buy requires at least some cash and asks in book */
                if (engine->client_portfolio.cash_balance <= 0.01) {
                    engine_set_status(engine, "Error: Insufficient USD cash balance for Market Buy.");
                    return false;
                }
                if (engine->book.asks == NULL) {
                    engine_set_status(engine, "Error: No asks available for Market Buy.");
                    return false;
                }
            }
        } else {
            /* Sell check */
            if (!portfolio_can_afford_sell(&engine->client_portfolio, quantity)) {
                engine_set_status(engine, "Error: Insufficient BTC asset balance for Sell order.");
                return false;
            }
        }
    }

    int order_id = engine->next_order_id++;
    if (out_order_id) *out_order_id = order_id;

    Order* taker = order_create(order_id, user_id, side, type, price, quantity, time(NULL));
    if (!taker) {
        engine_set_status(engine, "Error: Memory allocation failed for Order.");
        return false;
    }

    /* Matching Algorithm (Price-Time Priority) */
    while (order_remaining_qty(taker) > 1e-8) {
        PriceLevel* opposite_level = (side == SIDE_BUY) ? engine->book.asks : engine->book.bids;
        if (!opposite_level) break;

        /* Check price crossing condition */
        if (type == ORDER_LIMIT) {
            if (side == SIDE_BUY && opposite_level->price > taker->price) break;
            if (side == SIDE_SELL && opposite_level->price < taker->price) break;
        }

        Order* maker = opposite_level->head;
        if (!maker) break;

        double match_price = maker->price;
        double rem_taker = order_remaining_qty(taker);
        double rem_maker = order_remaining_qty(maker);
        double match_qty = (rem_taker < rem_maker) ? rem_taker : rem_maker;

        /* For Client Market Buy: prevent spending more than available cash */
        if (user_id == CLIENT_USER_ID && side == SIDE_BUY && type == ORDER_MARKET) {
            double cost = match_qty * match_price;
            if (cost > engine->client_portfolio.cash_balance) {
                match_qty = engine->client_portfolio.cash_balance / match_price;
                if (match_qty <= 1e-8) break;
            }
        }

        /* Execute Trade */
        taker->filled_quantity += match_qty;
        maker->filled_quantity += match_qty;
        opposite_level->total_volume -= match_qty;
        if (opposite_level->total_volume < 1e-9) opposite_level->total_volume = 0.0;

        /* Update Market Statistics */
        engine->last_price = match_price;
        if (match_price > engine->session_high) engine->session_high = match_price;
        if (match_price < engine->session_low) engine->session_low = match_price;
        engine->total_session_volume += match_qty;

        /* Update Current OHLCV Candle */
        if (engine->candle_count > 0) {
            Candle* c = &engine->candle_history[engine->candle_count - 1];
            if (c->volume <= 1e-9 && engine->current_tick == 0) {
                /* First trade on initial baseline candle */
                c->open = match_price;
                c->high = match_price;
                c->low = match_price;
            }
            if (match_price > c->high) c->high = match_price;
            if (match_price < c->low) c->low = match_price;
            c->close = match_price;
            c->volume += match_qty;
        }

        /* Update Portfolios */
        int buyer_id = (side == SIDE_BUY) ? user_id : maker->user_id;
        int seller_id = (side == SIDE_SELL) ? user_id : maker->user_id;

        if (maker->user_id == CLIENT_USER_ID) {
            if (maker->side == SIDE_BUY) {
                /* Maker client had locked funds at maker->price */
                double locked_cost = match_qty * maker->price;
                engine->client_portfolio.locked_cash -= locked_cost;
                portfolio_on_trade(&engine->client_portfolio, SIDE_BUY, match_price, match_qty);
                engine_record_client_history(engine, maker->id, EVENT_BUY_FILLED,
                                             SIDE_BUY, maker->type, match_price, match_qty, 0.0);
            } else {
                /* Maker client had locked asset */
                double trade_pnl = (engine->client_portfolio.avg_buy_price > 0.0)
                                   ? (match_price - engine->client_portfolio.avg_buy_price) * match_qty
                                   : 0.0;
                engine->client_portfolio.locked_asset -= match_qty;
                portfolio_on_trade(&engine->client_portfolio, SIDE_SELL, match_price, match_qty);
                engine_record_client_history(engine, maker->id, EVENT_SELL_FILLED,
                                             SIDE_SELL, maker->type, match_price, match_qty, trade_pnl);
            }
        }

        if (taker->user_id == CLIENT_USER_ID) {
            if (taker->side == SIDE_BUY) {
                double trade_cost = match_qty * match_price;
                engine->client_portfolio.cash_balance -= trade_cost;
                portfolio_on_trade(&engine->client_portfolio, SIDE_BUY, match_price, match_qty);
                engine_record_client_history(engine, taker->id, EVENT_BUY_FILLED,
                                             SIDE_BUY, taker->type, match_price, match_qty, 0.0);
            } else {
                double trade_pnl = (engine->client_portfolio.avg_buy_price > 0.0)
                                   ? (match_price - engine->client_portfolio.avg_buy_price) * match_qty
                                   : 0.0;
                engine->client_portfolio.asset_balance -= match_qty;
                portfolio_on_trade(&engine->client_portfolio, SIDE_SELL, match_price, match_qty);
                engine_record_client_history(engine, taker->id, EVENT_SELL_FILLED,
                                             SIDE_SELL, taker->type, match_price, match_qty, trade_pnl);
            }
        }

        /* Record Trade Event */
        Trade trade;
        trade.trade_id = engine->next_trade_id++;
        trade.maker_order_id = maker->id;
        trade.taker_order_id = taker->id;
        trade.buyer_user_id = buyer_id;
        trade.seller_user_id = seller_id;
        trade.taker_side = side;
        trade.price = match_price;
        trade.quantity = match_qty;
        trade.timestamp = time(NULL);

        engine_record_trade(engine, &trade);

        /* If maker order is completely filled, remove and free it */
        if (order_is_filled(maker)) {
            orderbook_remove_order(&engine->book, maker);
            order_free(maker);
        }

        /* For Market orders that hit their budget limit */
        if (user_id == CLIENT_USER_ID && side == SIDE_BUY && type == ORDER_MARKET &&
            engine->client_portfolio.cash_balance < 0.01) {
            break;
        }
    }

    /* Handling remaining volume */
    if (order_remaining_qty(taker) > 1e-8) {
        if (type == ORDER_LIMIT) {
            /* Rest of Limit order is added to the Order Book */
            double rem = order_remaining_qty(taker);
            if (user_id == CLIENT_USER_ID) {
                portfolio_lock_funds(&engine->client_portfolio, side, price, rem);
                engine_record_client_history(engine, order_id, EVENT_LIMIT_PLACED,
                                             side, ORDER_LIMIT, price, rem, 0.0);
            }
            orderbook_add_order(&engine->book, taker);
            snprintf(engine->status_message, sizeof(engine->status_message),
                     "Limit Order #%d placed on book (Remaining: %.4f @ $%.2f).",
                     order_id, rem, price);
        } else {
            /* Unfilled Market Order portion is cancelled */
            snprintf(engine->status_message, sizeof(engine->status_message),
                     "Market Order #%d executed %.4f (Unfilled remainder cancelled).",
                     order_id, taker->filled_quantity);
            order_free(taker);
        }
    } else {
        snprintf(engine->status_message, sizeof(engine->status_message),
                 "Order #%d completely filled (%.4f @ avg market prices).",
                 order_id, taker->filled_quantity);
        order_free(taker);
    }

    return true;
}

bool engine_cancel_order(Engine* engine, int order_id, OrderSide side, int user_id) {
    if (!engine) return false;

    Order* ord = orderbook_find_order(&engine->book, order_id, side);
    if (!ord) {
        engine_set_status(engine, "Error: Order not found.");
        return false;
    }

    if (ord->user_id != user_id) {
        engine_set_status(engine, "Error: Unauthorized to cancel this order.");
        return false;
    }

    double rem_qty = order_remaining_qty(ord);
    double ord_price = ord->price;
    OrderType ord_type = ord->type;
    if (user_id == CLIENT_USER_ID) {
        portfolio_unlock_funds(&engine->client_portfolio, side, ord_price, rem_qty);
        engine_record_client_history(engine, order_id, EVENT_ORDER_CANCELLED,
                                     side, ord_type, ord_price, rem_qty, 0.0);
    }

    orderbook_remove_order(&engine->book, ord);
    order_free(ord);

    snprintf(engine->status_message, sizeof(engine->status_message),
             "Order #%d cancelled successfully (Unlocked funds).", order_id);
    return true;
}

const Trade* engine_get_recent_trades(const Engine* engine, int* out_count) {
    if (!engine || !out_count) return NULL;
    *out_count = engine->trade_history_count;
    return engine->trade_history;
}

void engine_begin_tick_candle(Engine* engine) {
    if (!engine) return;

    engine->current_tick++;

    Candle next_candle;
    next_candle.tick_id = engine->current_tick;
    next_candle.open = engine->last_price;
    next_candle.high = engine->last_price;
    next_candle.low = engine->last_price;
    next_candle.close = engine->last_price;
    next_candle.volume = 0.0;

    if (engine->candle_count < MAX_CANDLE_HISTORY) {
        engine->candle_history[engine->candle_count++] = next_candle;
    } else {
        for (int i = 0; i < MAX_CANDLE_HISTORY - 1; i++) {
            engine->candle_history[i] = engine->candle_history[i + 1];
        }
        engine->candle_history[MAX_CANDLE_HISTORY - 1] = next_candle;
    }
}

const Candle* engine_get_candles(const Engine* engine, int* out_count) {
    if (!engine || !out_count) return NULL;
    *out_count = engine->candle_count;
    return engine->candle_history;
}

const ClientHistoryEntry* engine_get_client_history(const Engine* engine, int* out_count) {
    if (!engine || !out_count) return NULL;
    *out_count = engine->client_history_count;
    return engine->client_history;
}

void engine_load_client_history(Engine* engine, const char* filepath) {
    if (!engine || !filepath) return;
    int loaded = storage_load_client_history(engine->client_history, MAX_CLIENT_HISTORY, filepath);
    engine->client_history_count = loaded;
    int max_id = 0;
    for (int i = 0; i < loaded; i++) {
        if (engine->client_history[i].record_id > max_id) {
            max_id = engine->client_history[i].record_id;
        }
    }
    engine->next_history_id = max_id + 1;
}

void engine_clear_client_history(Engine* engine) {
    if (!engine) return;
    engine->client_history_count = 0;
    engine->next_history_id = 1;
}
