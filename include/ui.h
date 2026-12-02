#ifndef UI_H
#define UI_H

#include "common.h"
#include "engine.h"

/* Clears terminal screen and resets cursor position */
void ui_clear_screen(void);

/* Renders the full Bloomberg-style Terminal Dashboard */
void ui_render_dashboard(const Engine* engine, MarketScenario scenario);

/* Displays the Educational Guide explaining financial & systems programming concepts */
void ui_show_guide(void);

/* Displays the client's personal Buy/Sell/Limit/Cancel history screen.
 * filter_mode: 1=All, 2=Filled Trades, 3=Limits Placed, 4=Cancelled Orders */
void ui_show_client_history(const Engine* engine, int filter_mode);

/* Displays a formatted modal prompt and waits for user confirmation */
void ui_press_enter_to_continue(void);

/* Displays a beginner-friendly Price Assistant before entering Limit Order price */
void ui_show_limit_price_assistant(const Engine* engine, OrderSide side);

/* Displays live feedback (profit/loss preview & max qty) after choosing a Limit price */
void ui_show_limit_qty_hint(const Engine* engine, OrderSide side, double chosen_price);

/* Displays a beginner-friendly Market Order Assistant before entering quantity */
void ui_show_market_order_assistant(const Engine* engine, OrderSide side);

/* Reads an integer safely from stdin */
int ui_get_int(const char* prompt, int min_val, int max_val);

/* Reads a double safely from stdin */
double ui_get_double(const char* prompt, double min_val, double max_val);

#endif /* UI_H */
