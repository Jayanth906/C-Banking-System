#include "banking.h"
#include "storage.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void) {
    srand((unsigned int)time(NULL));

    BankSystem bank;
    bank_init(&bank);

    if (storage_load(&bank, DATA_FILENAME) != 0) {
        fprintf(stderr, "Warning: Could not load existing data from '%s'. Starting fresh.\n", DATA_FILENAME);
    } else if (bank.count > 0) {
        printf("Loaded %zu account(s) from '%s'.\n", bank.count, DATA_FILENAME);
    }

    int running = 1;
    while (running) {
        display_main_menu();
        int choice = -1;
        if (!read_int("Select an option (0-9): ", &choice)) {
            if (feof(stdin)) {
                break;
            }
            printf("Invalid input. Please enter a number between 0 and 9.\n");
            continue;
        }

        switch (choice) {
            case 1:
                handle_create_account(&bank);
                break;
            case 2:
                handle_update_account(&bank);
                break;
            case 3:
                handle_delete_account(&bank);
                break;
            case 4:
                handle_view_account(&bank);
                break;
            case 5:
                handle_deposit_money(&bank);
                break;
            case 6:
                handle_withdraw_money(&bank);
                break;
            case 7:
                handle_view_all_accounts(&bank);
                break;
            case 8:
                handle_transaction_history(&bank);
                break;
            case 9:
                handle_save_accounts(&bank, DATA_FILENAME);
                break;
            case 0:
                handle_save_accounts(&bank, DATA_FILENAME);
                printf("Thank you for using the Banking Management System. Goodbye!\n");
                running = 0;
                break;
            default:
                printf("Invalid selection. Please choose an option between 0 and 9.\n");
                break;
        }
    }

    bank_free(&bank);
    return 0;
}
