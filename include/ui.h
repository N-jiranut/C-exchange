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

/* Displays a formatted modal prompt and waits for user confirmation */
void ui_press_enter_to_continue(void);

/* Reads an integer safely from stdin */
int ui_get_int(const char* prompt, int min_val, int max_val);

/* Reads a double safely from stdin */
double ui_get_double(const char* prompt, double min_val, double max_val);

#endif /* UI_H */
