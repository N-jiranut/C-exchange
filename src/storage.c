#include "storage.h"

bool storage_save_portfolio(const Portfolio* p, const char* filepath) {
    if (!p || !filepath) return false;

    FILE* fp = fopen(filepath, "wb");
    if (!fp) return false;

    size_t written = fwrite(p, sizeof(Portfolio), 1, fp);
    fclose(fp);

    return (written == 1);
}

bool storage_load_portfolio(Portfolio* p, const char* filepath) {
    if (!p || !filepath) return false;

    FILE* fp = fopen(filepath, "rb");
    if (!fp) return false;

    Portfolio temp;
    size_t read_bytes = fread(&temp, sizeof(Portfolio), 1, fp);
    fclose(fp);

    if (read_bytes == 1) {
        *p = temp;
        return true;
    }
    return false;
}

bool storage_append_trade(const Trade* trade, const char* filepath) {
    if (!trade || !filepath) return false;

    FILE* fp = fopen(filepath, "a");
    if (!fp) return false;

    char time_str[32];
    struct tm* tm_info = localtime(&trade->timestamp);
    if (tm_info) {
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm_info);
    } else {
        snprintf(time_str, sizeof(time_str), "UNKNOWN_TIME");
    }

    fprintf(fp, "[%s] Trade #%05d | MakerOrder:%05d | TakerOrder:%05d | %s | Price: $%.2f | Qty: %.4f | Buyer:%d | Seller:%d\n",
            time_str,
            trade->trade_id,
            trade->maker_order_id,
            trade->taker_order_id,
            (trade->taker_side == SIDE_BUY) ? "BUY " : "SELL",
            trade->price,
            trade->quantity,
            trade->buyer_user_id,
            trade->seller_user_id);

    fclose(fp);
    return true;
}

bool storage_clear_log(const char* filepath) {
    if (!filepath) return false;
    FILE* fp = fopen(filepath, "w");
    if (fp) {
        fclose(fp);
        return true;
    }
    return false;
}

static const char* history_event_to_tag(HistoryEventType ev) {
    switch (ev) {
        case EVENT_BUY_FILLED:      return "BUY_FILLED";
        case EVENT_SELL_FILLED:     return "SELL_FILLED";
        case EVENT_LIMIT_PLACED:    return "LIMIT_PLACED";
        case EVENT_ORDER_CANCELLED: return "ORDER_CANCELLED";
        default:                    return "UNKNOWN";
    }
}

static bool history_tag_to_event(const char* tag, HistoryEventType* out_ev) {
    if (!tag || !out_ev) return false;
    if (strcmp(tag, "BUY_FILLED") == 0)      { *out_ev = EVENT_BUY_FILLED; return true; }
    if (strcmp(tag, "SELL_FILLED") == 0)     { *out_ev = EVENT_SELL_FILLED; return true; }
    if (strcmp(tag, "LIMIT_PLACED") == 0)    { *out_ev = EVENT_LIMIT_PLACED; return true; }
    if (strcmp(tag, "ORDER_CANCELLED") == 0) { *out_ev = EVENT_ORDER_CANCELLED; return true; }
    return false;
}

bool storage_append_client_history(const ClientHistoryEntry* entry, const char* filepath) {
    if (!entry || !filepath) return false;

    FILE* fp = fopen(filepath, "a");
    if (!fp) return false;

    char time_str[32];
    struct tm* tm_info = localtime(&entry->timestamp);
    if (tm_info) {
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm_info);
    } else {
        snprintf(time_str, sizeof(time_str), "UNKNOWN_TIME");
    }

    fprintf(fp, "[%s] #%04d | Order:#%04d | %s | %s | %s | Price:%.2f | Qty:%.4f | Total:%.2f | PnL:%+.2f | TS:%ld\n",
            time_str,
            entry->record_id,
            entry->order_id,
            history_event_to_tag(entry->event_type),
            (entry->side == SIDE_BUY) ? "BUY" : "SELL",
            (entry->order_type == ORDER_LIMIT) ? "LIMIT" : "MARKET",
            entry->price,
            entry->quantity,
            entry->total_usd,
            entry->realized_pnl,
            (long)entry->timestamp);

    fclose(fp);
    return true;
}

int storage_load_client_history(ClientHistoryEntry* out_entries, int max_entries, const char* filepath) {
    if (!out_entries || max_entries <= 0 || !filepath) return 0;

    FILE* fp = fopen(filepath, "r");
    if (!fp) return 0;

    char line[512];
    int count = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        ClientHistoryEntry e;
        char ev_tag[32];
        char side_tag[16];
        char type_tag[16];
        long ts_val = 0;

        /* Skip "[YYYY-MM-DD HH:MM:SS] " prefix by locating "] #" */
        const char* start = strstr(line, "] #");
        if (!start) continue;

        int parsed = sscanf(start,
            "] #%d | Order:#%d | %31s | %15s | %15s | Price:%lf | Qty:%lf | Total:%lf | PnL:%lf | TS:%ld",
            &e.record_id, &e.order_id, ev_tag, side_tag, type_tag,
            &e.price, &e.quantity, &e.total_usd, &e.realized_pnl, &ts_val);

        if (parsed == 10 && history_tag_to_event(ev_tag, &e.event_type)) {
            e.side = (strcmp(side_tag, "BUY") == 0) ? SIDE_BUY : SIDE_SELL;
            e.order_type = (strcmp(type_tag, "LIMIT") == 0) ? ORDER_LIMIT : ORDER_MARKET;
            e.timestamp = (time_t)ts_val;

            if (count < max_entries) {
                out_entries[count++] = e;
            } else {
                for (int i = 0; i < max_entries - 1; i++) {
                    out_entries[i] = out_entries[i + 1];
                }
                out_entries[max_entries - 1] = e;
            }
        }
    }

    fclose(fp);
    return count;
}
