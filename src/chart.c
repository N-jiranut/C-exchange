#include "chart.h"
#include "bot.h"
#include "ui.h"

#define CHART_HEIGHT        16
#define VOLUME_HEIGHT       4
#define MAX_VISIBLE_CANDLES 40

static int price_to_row(double price, double min_p, double max_p, int height) {
    double range = max_p - min_p;
    if (range <= 1e-9) return height / 2;

    double ratio = (price - min_p) / range;
    if (ratio < 0.0) ratio = 0.0;
    if (ratio > 1.0) ratio = 1.0;

    int row = (int)floor((1.0 - ratio) * (double)(height - 1) + 0.5);
    if (row < 0) row = 0;
    if (row >= height) row = height - 1;
    return row;
}

void chart_render_mini_trend(const Engine* engine) {
    if (!engine) return;

    int count = 0;
    const Candle* candles = engine_get_candles(engine, &count);
    if (!candles || count <= 0) return;

    int start = (count > MAX_VISIBLE_CANDLES) ? (count - MAX_VISIBLE_CANDLES) : 0;
    int visible = count - start;

    double min_p = candles[start].close;
    double max_p = candles[start].close;
    for (int i = start; i < count; i++) {
        if (candles[i].close < min_p) min_p = candles[i].close;
        if (candles[i].close > max_p) max_p = candles[i].close;
    }

    double first_p = candles[start].open;
    double last_p = candles[count - 1].close;
    double delta = last_p - first_p;
    double pct = (first_p > 1e-9) ? (delta / first_p) * 100.0 : 0.0;

    /* 7 pure-ASCII height glyphs from low to high */
    static const char LEVELS[] = "._-=+*^";
    const int num_levels = 7;

    printf(ANSI_DIM " TREND (%2d ticks): " ANSI_RESET "[", visible);
    for (int i = start; i < count; i++) {
        double p = candles[i].close;
        int idx = 3; /* middle level if flat */
        if (max_p - min_p > 1e-6) {
            double norm = (p - min_p) / (max_p - min_p);
            idx = (int)floor(norm * (double)(num_levels - 1) + 0.5);
            if (idx < 0) idx = 0;
            if (idx >= num_levels) idx = num_levels - 1;
        }

        const char* color = ANSI_FG_BYELLOW;
        if (i > start) {
            if (p > candles[i - 1].close + 1e-6) color = ANSI_FG_BGREEN;
            else if (p < candles[i - 1].close - 1e-6) color = ANSI_FG_BRED;
        }
        printf("%s%c" ANSI_RESET, color, LEVELS[idx]);
    }
    /* Pad remaining slots for tidy alignment */
    for (int i = visible; i < MAX_VISIBLE_CANDLES; i++) {
        putchar(' ');
    }

    const char* chg_color = (delta >= 0.0) ? ANSI_FG_BGREEN : ANSI_FG_BRED;
    printf("]  CHG: %s$%+.2f (%+.2f%%)" ANSI_RESET "\n", chg_color, delta, pct);
}

void chart_render_full(const Engine* engine, MarketScenario scenario, ChartMode mode) {
    if (!engine) return;

    ui_clear_screen();

    int count = 0;
    const Candle* candles = engine_get_candles(engine, &count);
    if (!candles || count <= 0) return;

    int start = (count > MAX_VISIBLE_CANDLES) ? (count - MAX_VISIBLE_CANDLES) : 0;
    int visible = count - start;

    /* Compute visible price and volume bounds */
    double min_p = candles[start].low;
    double max_p = candles[start].high;
    double max_vol = 0.0;

    for (int i = start; i < count; i++) {
        if (mode == CHART_MODE_CANDLESTICK) {
            if (candles[i].low < min_p) min_p = candles[i].low;
            if (candles[i].high > max_p) max_p = candles[i].high;
        } else {
            if (candles[i].close < min_p) min_p = candles[i].close;
            if (candles[i].close > max_p) max_p = candles[i].close;
        }
        if (candles[i].volume > max_vol) max_vol = candles[i].volume;
    }

    /* Add gentle vertical padding so points never clip awkwardly */
    double raw_range = max_p - min_p;
    double pad = (raw_range > 1.0) ? (raw_range * 0.08) : (max_p * 0.002);
    if (pad < 5.0) pad = 5.0;
    min_p -= pad;
    max_p += pad;
    if (min_p < 0.0) min_p = 0.0;

    /* Check if client holds BTC so we can draw an Avg Entry reference line */
    const Portfolio* port = &engine->client_portfolio;
    double held_btc = port->asset_balance + port->locked_asset;
    int avg_row = -1;
    if (held_btc > 1e-8 && port->avg_buy_price >= min_p && port->avg_buy_price <= max_p) {
        avg_row = price_to_row(port->avg_buy_price, min_p, max_p, CHART_HEIGHT);
    }

    /* Banner */
    const char* mode_label = (mode == CHART_MODE_CANDLESTICK)
                             ? "OHLC CANDLESTICK CHART"
                             : "CLOSING PRICE LINE CHART";

    printf(ANSI_BG_DARKGRAY ANSI_FG_BWHITE ANSI_BOLD
           " ===================================================================================================== \n"
           "   C-EXCHANGE LIVE PRICE CHART // %-28s // %-35s \n"
           " ===================================================================================================== "
           ANSI_RESET "\n",
           mode_label, ASSET_SYMBOL);

    /* Summary Header */
    const Candle* latest = &candles[count - 1];
    double first_open = candles[start].open;
    double delta = latest->close - first_open;
    double pct = (first_open > 1e-9) ? (delta / first_open) * 100.0 : 0.0;
    const char* delta_color = (delta >= 0.0) ? ANSI_FG_BGREEN : ANSI_FG_BRED;

    printf(ANSI_BOLD " LAST: " ANSI_FG_BWHITE "$%-9.2f" ANSI_RESET " | "
           "CHANGE: %s$%+-8.2f (%+.2f%%)" ANSI_RESET " | "
           "HIGH: " ANSI_FG_BGREEN "$%-9.2f" ANSI_RESET " | "
           "LOW: " ANSI_FG_BRED "$%-9.2f" ANSI_RESET " | "
           "TICKS: %d\n",
           engine->last_price, delta_color, delta, pct,
           engine->session_high, engine->session_low, engine->current_tick);

    printf(ANSI_DIM " SCENARIO: " ANSI_RESET ANSI_BOLD "%s%-50s" ANSI_RESET
           ANSI_DIM "  AVG ENTRY: " ANSI_RESET ANSI_FG_BCYAN "$%.2f" ANSI_RESET "\n",
           bot_scenario_color(scenario), bot_scenario_to_string(scenario), port->avg_buy_price);
    printf(ANSI_DIM " INSIGHT : " ANSI_RESET "%s\n", bot_scenario_hint(scenario));
    printf("-----------------------------------------------------------------------------------------------------\n");

    /* Precompute candle rows for line mode vertical connectors */
    int close_rows[MAX_VISIBLE_CANDLES];
    for (int j = 0; j < visible; j++) {
        close_rows[j] = price_to_row(candles[start + j].close, min_p, max_p, CHART_HEIGHT);
    }

    /* Render Main Price Plot (CHART_HEIGHT rows) */
    for (int r = 0; r < CHART_HEIGHT; r++) {
        double row_price = max_p - ((double)r / (double)(CHART_HEIGHT - 1)) * (max_p - min_p);

        /* Y-Axis Price Label */
        printf(ANSI_DIM " $%9.2f " ANSI_RESET "| ", row_price);

        for (int j = 0; j < visible; j++) {
            const Candle* c = &candles[start + j];
            bool is_bull = (c->close >= c->open);
            bool is_doji = (fabs(c->close - c->open) < 1e-6);

            if (mode == CHART_MODE_CANDLESTICK) {
                int high_r = price_to_row(c->high, min_p, max_p, CHART_HEIGHT);
                int low_r = price_to_row(c->low, min_p, max_p, CHART_HEIGHT);
                int open_r = price_to_row(c->open, min_p, max_p, CHART_HEIGHT);
                int close_r = close_rows[j];
                int body_top = (open_r < close_r) ? open_r : close_r;
                int body_bot = (open_r > close_r) ? open_r : close_r;

                const char* col = is_bull ? ANSI_FG_BGREEN : ANSI_FG_BRED;

                if (r >= body_top && r <= body_bot) {
                    if (is_doji) {
                        printf(ANSI_FG_BYELLOW "-" ANSI_RESET);
                    } else {
                        printf("%s#" ANSI_RESET, col);
                    }
                } else if (r >= high_r && r <= low_r) {
                    printf("%s|" ANSI_RESET, col);
                } else if (r == avg_row) {
                    printf(ANSI_FG_BCYAN "-" ANSI_RESET);
                } else {
                    putchar(' ');
                }
            } else {
                /* Line / Area Chart Mode */
                int cur_r = close_rows[j];
                const char* col = ANSI_FG_BYELLOW;
                if (j > 0) {
                    if (c->close > candles[start + j - 1].close + 1e-6) col = ANSI_FG_BGREEN;
                    else if (c->close < candles[start + j - 1].close - 1e-6) col = ANSI_FG_BRED;
                }

                bool is_connector = false;
                if (j > 0) {
                    int prev_r = close_rows[j - 1];
                    int top_r = (cur_r < prev_r) ? cur_r : prev_r;
                    int bot_r = (cur_r > prev_r) ? cur_r : prev_r;
                    if (r > top_r && r < bot_r) {
                        is_connector = true;
                    }
                }

                if (r == cur_r) {
                    printf("%s*" ANSI_RESET, col);
                } else if (is_connector) {
                    printf("%s|" ANSI_RESET, col);
                } else if (r == avg_row) {
                    printf(ANSI_FG_BCYAN "-" ANSI_RESET);
                } else if (r > cur_r) {
                    printf(ANSI_DIM "." ANSI_RESET);
                } else {
                    putchar(' ');
                }
            }

            /* Spacing column between ticks */
            if (r == avg_row) {
                printf(ANSI_FG_BCYAN "-" ANSI_RESET);
            } else {
                putchar(' ');
            }
        }

        /* Pad remaining width if fewer than MAX_VISIBLE_CANDLES */
        for (int j = visible; j < MAX_VISIBLE_CANDLES; j++) {
            if (r == avg_row) {
                printf(ANSI_FG_BCYAN "--" ANSI_RESET);
            } else {
                printf("  ");
            }
        }

        if (r == avg_row) {
            printf(" " ANSI_BOLD ANSI_FG_BCYAN "<AVG" ANSI_RESET);
        }
        putchar('\n');
    }

    /* Divider between Price Chart and Volume Sub-Chart */
    printf(" ------------+-------------------------------------------------------------------------------------\n");

    /* Render Volume Sub-Chart (VOLUME_HEIGHT rows) */
    for (int r = 0; r < VOLUME_HEIGHT; r++) {
        if (r == 0) {
            printf(ANSI_DIM " VOL %6.2f  " ANSI_RESET "| ", max_vol);
        } else if (r == VOLUME_HEIGHT - 1) {
            printf(ANSI_DIM " BTC   0.00  " ANSI_RESET "| ");
        } else {
            printf("             | ");
        }

        int threshold_level = VOLUME_HEIGHT - r;
        for (int j = 0; j < visible; j++) {
            const Candle* c = &candles[start + j];
            int bar_h = 0;
            if (max_vol > 1e-9 && c->volume > 1e-9) {
                bar_h = (int)ceil((c->volume / max_vol) * (double)VOLUME_HEIGHT);
                if (bar_h < 1) bar_h = 1;
                if (bar_h > VOLUME_HEIGHT) bar_h = VOLUME_HEIGHT;
            }

            if (bar_h >= threshold_level) {
                const char* col = (c->close >= c->open) ? ANSI_FG_GREEN : ANSI_FG_RED;
                printf("%s|" ANSI_RESET " ", col);
            } else {
                printf("  ");
            }
        }
        putchar('\n');
    }

    /* X-Axis Tick Timeline */
    printf(" ------------+-------------------------------------------------------------------------------------\n");
    printf("   TICK      | ");
    for (int j = 0; j < visible; j += 5) {
        printf("T%-8d ", candles[start + j].tick_id);
    }
    printf("\n");
    printf("-----------------------------------------------------------------------------------------------------\n");

    /* Latest Candle OHLCV Details + Beginner Legend */
    printf(ANSI_BOLD " LATEST CANDLE (Tick #%d): " ANSI_RESET
           "O: $%.2f | H: " ANSI_FG_BGREEN "$%.2f" ANSI_RESET " | L: " ANSI_FG_BRED "$%.2f" ANSI_RESET
           " | C: $%.2f | Vol: %.4f BTC\n",
           latest->tick_id, latest->open, latest->high, latest->low, latest->close, latest->volume);

    if (mode == CHART_MODE_CANDLESTICK) {
        printf(ANSI_DIM " LEGEND: " ANSI_RESET
               ANSI_FG_BGREEN "#" ANSI_RESET "=Price Up  "
               ANSI_FG_BRED "#" ANSI_RESET "=Price Down  "
               ANSI_FG_BYELLOW "-" ANSI_RESET "=Flat  "
               "|=High/Low Wick  "
               ANSI_FG_BCYAN "---" ANSI_RESET "=Your Avg Entry Price\n");
    } else {
        printf(ANSI_DIM " LEGEND: " ANSI_RESET
               ANSI_FG_BGREEN "*" ANSI_RESET "=Rising Close  "
               ANSI_FG_BRED "*" ANSI_RESET "=Falling Close  "
               ANSI_DIM "." ANSI_RESET "=Price Area  "
               ANSI_FG_BCYAN "---" ANSI_RESET "=Your Avg Entry Price\n");
    }

    if (engine->status_message[0] == '[') {
        printf(ANSI_BG_RED ANSI_FG_BWHITE ANSI_BOLD " EVENT " ANSI_RESET " "
               ANSI_BOLD ANSI_FG_BYELLOW "%s\n" ANSI_RESET, engine->status_message);
    }

    if (count <= 2) {
        printf(ANSI_FG_BYELLOW " TIP: Press [2] or [3] below to simulate market ticks and watch the chart build live!\n" ANSI_RESET);
    }

    printf("-----------------------------------------------------------------------------------------------------\n");
    printf(ANSI_BOLD " [1] Switch Chart Mode (%s)   [2] Step +1 Tick   [3] Animate +10 Ticks   [4] Scenario   [0] Back\n" ANSI_RESET,
           (mode == CHART_MODE_CANDLESTICK) ? "To Line" : "To Candlestick");
    printf("=====================================================================================================\n");
}
