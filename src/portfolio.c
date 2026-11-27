#include "portfolio.h"

void portfolio_init(Portfolio* p, int user_id, double initial_cash, double initial_asset) {
    if (!p) return;
    p->user_id = user_id;
    p->cash_balance = initial_cash;
    p->asset_balance = initial_asset;
    p->locked_cash = 0.0;
    p->locked_asset = 0.0;
    p->avg_buy_price = 0.0;
    p->realized_pnl = 0.0;
    p->total_trades = 0;
    p->winning_trades = 0;
}

bool portfolio_can_afford_buy(const Portfolio* p, double price, double quantity) {
    if (!p) return false;
    double required_cash = price * quantity;
    return (p->cash_balance >= required_cash - 1e-9);
}

bool portfolio_can_afford_sell(const Portfolio* p, double quantity) {
    if (!p) return false;
    return (p->asset_balance >= quantity - 1e-9);
}

bool portfolio_lock_funds(Portfolio* p, OrderSide side, double price, double quantity) {
    if (!p) return false;

    if (side == SIDE_BUY) {
        double cost = price * quantity;
        if (p->cash_balance < cost - 1e-9) return false;
        p->cash_balance -= cost;
        p->locked_cash += cost;
    } else {
        if (p->asset_balance < quantity - 1e-9) return false;
        p->asset_balance -= quantity;
        p->locked_asset += quantity;
    }
    return true;
}

void portfolio_unlock_funds(Portfolio* p, OrderSide side, double price, double quantity) {
    if (!p) return;

    if (side == SIDE_BUY) {
        double refund = price * quantity;
        if (refund > p->locked_cash) refund = p->locked_cash;
        p->locked_cash -= refund;
        p->cash_balance += refund;
    } else {
        double refund = quantity;
        if (refund > p->locked_asset) refund = p->locked_asset;
        p->locked_asset -= refund;
        p->asset_balance += refund;
    }
}

void portfolio_on_trade(Portfolio* p, OrderSide user_side, double trade_price, double trade_quantity) {
    if (!p || trade_quantity <= 0.0) return;

    if (user_side == SIDE_BUY) {
        /* User bought asset */
        double total_old_cost = p->asset_balance * p->avg_buy_price;
        double new_trade_cost = trade_quantity * trade_price;
        double new_total_asset = p->asset_balance + trade_quantity;

        if (new_total_asset > 1e-9) {
            p->avg_buy_price = (total_old_cost + new_trade_cost) / new_total_asset;
        } else {
            p->avg_buy_price = 0.0;
        }

        p->asset_balance = new_total_asset;
        /* Note: Cash deduction for BUY is handled in engine depending on whether it was locked or immediate */
    } else {
        /* User sold asset */
        double trade_revenue = trade_quantity * trade_price;
        p->cash_balance += trade_revenue;

        /* Calculate Realized P&L if we had an average entry price */
        if (p->avg_buy_price > 0.0) {
            double cost_basis = trade_quantity * p->avg_buy_price;
            double pnl = trade_revenue - cost_basis;
            p->realized_pnl += pnl;

            p->total_trades++;
            if (pnl > 0.0) {
                p->winning_trades++;
            }
        }

        /* If user sold all asset, reset average price */
        if (p->asset_balance + p->locked_asset <= 1e-9) {
            p->avg_buy_price = 0.0;
        }
    }
}

double portfolio_get_total_equity(const Portfolio* p, double current_price) {
    if (!p) return 0.0;
    double total_cash = p->cash_balance + p->locked_cash;
    double total_asset = p->asset_balance + p->locked_asset;
    return total_cash + (total_asset * current_price);
}

double portfolio_get_unrealized_pnl(const Portfolio* p, double current_price) {
    if (!p || p->avg_buy_price <= 0.0) return 0.0;
    double total_asset = p->asset_balance + p->locked_asset;
    if (total_asset <= 1e-9) return 0.0;
    return (current_price - p->avg_buy_price) * total_asset;
}

double portfolio_get_win_rate(const Portfolio* p) {
    if (!p || p->total_trades == 0) return 0.0;
    return ((double)p->winning_trades / (double)p->total_trades) * 100.0;
}
