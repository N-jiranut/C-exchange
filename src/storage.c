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
