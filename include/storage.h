#ifndef STORAGE_H
#define STORAGE_H

#include "common.h"
#include "portfolio.h"

/* Saves user portfolio binary state to file */
bool storage_save_portfolio(const Portfolio* p, const char* filepath);

/* Loads user portfolio binary state from file */
bool storage_load_portfolio(Portfolio* p, const char* filepath);

/* Appends an executed trade record to the audit transaction log file */
bool storage_append_trade(const Trade* trade, const char* filepath);

/* Clears transaction log file */
bool storage_clear_log(const char* filepath);

#endif /* STORAGE_H */
