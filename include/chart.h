#ifndef CHART_H
#define CHART_H

#include "common.h"
#include "engine.h"

/* Terminal Chart Display Modes */
typedef enum {
    CHART_MODE_CANDLESTICK = 0,
    CHART_MODE_LINE = 1
} ChartMode;

/* Renders a compact single-line ASCII price trend sparkline for the dashboard */
void chart_render_mini_trend(const Engine* engine);

/* Renders a full-screen pure-C ANSI terminal price & volume chart */
void chart_render_full(const Engine* engine, MarketScenario scenario, ChartMode mode);

#endif /* CHART_H */
