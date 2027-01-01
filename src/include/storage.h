#ifndef STORAGE_H
#define STORAGE_H

#include "banking.h"

/* Saves all customer accounts and transaction histories to a binary file.
 * Returns 0 on success, non-zero on error.
 */
int storage_save(const BankSystem *bank, const char *filename);

/* Loads all customer accounts and transaction histories from a binary file.
 * Returns 0 on success (including if file does not exist yet), non-zero on corruption/error.
 */
int storage_load(BankSystem *bank, const char *filename);

#endif /* STORAGE_H */
