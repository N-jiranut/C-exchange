#ifndef PORTFOLIO_H
#define PORTFOLIO_H

#include "common.h"

/* Portfolio and Wallet Management Struct */
typedef struct {
    int user_id;
    double cash_balance;        /* Available USD cash */
    double asset_balance;       /* Available BTC asset */
    double locked_cash;         /* Reserved in active buy limit orders */
    double locked_asset;        /* Reserved in active sell limit orders */
    double avg_buy_price;       /* Average entry price of currently held asset */
    double realized_pnl;        /* Cumulative realized profit/loss in USD */
    int total_trades;           /* Number of completed trades */
    int winning_trades;         /* Number of trades closed with profit */
} Portfolio;

/* Initializes a Portfolio with starting balances */
void portfolio_init(Portfolio* p, int user_id, double initial_cash, double initial_asset);

/* Checks if user has enough available cash for a buy order */
bool portfolio_can_afford_buy(const Portfolio* p, double price, double quantity);

/* Checks if user has enough available asset for a sell order */
bool portfolio_can_afford_sell(const Portfolio* p, double quantity);

/* Locks funds when a limit order is placed on the book */
bool portfolio_lock_funds(Portfolio* p, OrderSide side, double price, double quantity);

/* Unlocks funds when a limit order is canceled or partially filled */
void portfolio_unlock_funds(Portfolio* p, OrderSide side, double price, double quantity);

/* Updates portfolio balances and P&L upon a trade execution */
void portfolio_on_trade(Portfolio* p, OrderSide user_side, double trade_price, double trade_quantity);

/* Calculates total portfolio equity based on current market price */
double portfolio_get_total_equity(const Portfolio* p, double current_price);

/* Calculates unrealized profit/loss on currently held asset */
double portfolio_get_unrealized_pnl(const Portfolio* p, double current_price);

/* Returns win rate percentage (0.0 to 100.0) */
double portfolio_get_win_rate(const Portfolio* p);

#endif /* PORTFOLIO_H */
