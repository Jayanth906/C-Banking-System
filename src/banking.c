#include "banking.h"
#include "storage.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void bank_init(BankSystem *bank) {
    if (!bank) return;
    bank->accounts = NULL;
    bank->count = 0;
    bank->capacity = 0;
}

void bank_free(BankSystem *bank) {
    if (!bank) return;
    for (size_t i = 0; i < bank->count; i++) {
        free(bank->accounts[i].transactions);
        bank->accounts[i].transactions = NULL;
        bank->accounts[i].transaction_count = 0;
        bank->accounts[i].transaction_capacity = 0;
    }
    free(bank->accounts);
    bank->accounts = NULL;
    bank->count = 0;
    bank->capacity = 0;
}

const char *account_type_to_string(AccountType type) {
    switch (type) {
        case ACCOUNT_SAVINGS: return "Savings Account";
        case ACCOUNT_CURRENT: return "Current Account";
        default:              return "Unknown";
    }
}

int bank_find_account_index(const BankSystem *bank, const char *account_number) {
    if (!bank || !account_number) return -1;
    for (size_t i = 0; i < bank->count; i++) {
        if (strcmp(bank->accounts[i].account_number, account_number) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int bank_authenticate(const BankSystem *bank, const char *account_number, const char *pin) {
    if (!bank || !account_number || !pin) return -1;
    int idx = bank_find_account_index(bank, account_number);
    if (idx < 0) return -1;
    if (strcmp(bank->accounts[idx].pin, pin) != 0) {
        return -1;
    }
    return idx;
}

static int transaction_id_exists(const Account *acc, const char *txn_id) {
    for (size_t i = 0; i < acc->transaction_count; i++) {
        if (strcmp(acc->transactions[i].transaction_id, txn_id) == 0) {
            return 1;
        }
    }
    return 0;
}

static int account_add_transaction(Account *acc, const char *type, double amount, double balance_after) {
    if (!acc || !type) return -1;
    if (acc->transaction_count == acc->transaction_capacity) {
        size_t new_cap = (acc->transaction_capacity == 0) ? 8 : acc->transaction_capacity * 2;
        Transaction *new_arr = (Transaction *)realloc(acc->transactions, new_cap * sizeof(Transaction));
        if (!new_arr) return -1;
        acc->transactions = new_arr;
        acc->transaction_capacity = new_cap;
    }

    Transaction *txn = &acc->transactions[acc->transaction_count];
    memset(txn, 0, sizeof(*txn));

    do {
        generate_transaction_id(txn->transaction_id, sizeof(txn->transaction_id));
    } while (transaction_id_exists(acc, txn->transaction_id));

    strncpy(txn->type, type, TXN_TYPE_LEN - 1);
    txn->amount = amount;
    txn->balance_after = balance_after;
    get_current_datetime(txn->date_time, sizeof(txn->date_time));

    acc->transaction_count++;
    return 0;
}

int bank_create_account(
    BankSystem *bank,
    const char *name,
    const char *address,
    const char *phone,
    const char *email,
    const char *dob,
    int account_type_choice,
    double initial_deposit,
    Account **out_account
) {
    if (!bank) return -1;
    if (!is_non_empty(name) || !is_non_empty(address) ||
        !is_valid_phone(phone) || !is_valid_email(email) || !is_valid_date(dob)) {
        return -2; /* Invalid customer details */
    }
    if (account_type_choice != ACCOUNT_SAVINGS && account_type_choice != ACCOUNT_CURRENT) {
        return -3; /* Invalid account type */
    }
    if (initial_deposit < MIN_OPENING_BAL) {
        return -4; /* Below minimum opening balance */
    }

    if (bank->count == bank->capacity) {
        size_t new_cap = (bank->capacity == 0) ? 8 : bank->capacity * 2;
        Account *new_arr = (Account *)realloc(bank->accounts, new_cap * sizeof(Account));
        if (!new_arr) return -5;
        bank->accounts = new_arr;
        bank->capacity = new_cap;
    }

    Account *acc = &bank->accounts[bank->count];
    memset(acc, 0, sizeof(*acc));

    do {
        generate_account_number(acc->account_number, sizeof(acc->account_number));
    } while (bank_find_account_index(bank, acc->account_number) >= 0);

    generate_pin(acc->pin, sizeof(acc->pin));
    strncpy(acc->name, name, MAX_NAME_LEN - 1);
    strncpy(acc->address, address, MAX_ADDR_LEN - 1);
    strncpy(acc->phone, phone, MAX_PHONE_LEN - 1);
    strncpy(acc->email, email, MAX_EMAIL_LEN - 1);
    strncpy(acc->dob, dob, DATE_LEN - 1);
    get_current_date(acc->opening_date, sizeof(acc->opening_date));
    acc->type = (AccountType)account_type_choice;
    acc->balance = initial_deposit;

    if (account_add_transaction(acc, "Deposit", initial_deposit, acc->balance) != 0) {
        free(acc->transactions);
        acc->transactions = NULL;
        return -5;
    }

    bank->count++;
    if (out_account) {
        *out_account = acc;
    }
    return 0;
}

int bank_deposit(BankSystem *bank, const char *account_number, const char *pin, double amount) {
    int idx = bank_authenticate(bank, account_number, pin);
    if (idx < 0) return -1; /* Authentication failed */
    if (amount <= 0.0) return -2; /* Invalid amount */

    Account *acc = &bank->accounts[idx];
    acc->balance += amount;
    if (account_add_transaction(acc, "Deposit", amount, acc->balance) != 0) {
        acc->balance -= amount;
        return -3;
    }
    return 0;
}

int bank_withdraw(BankSystem *bank, const char *account_number, const char *pin, double amount) {
    int idx = bank_authenticate(bank, account_number, pin);
    if (idx < 0) return -1; /* Authentication failed */
    if (amount <= 0.0) return -2; /* Invalid amount */

    Account *acc = &bank->accounts[idx];
    if (amount > acc->balance) return -3; /* Insufficient balance */

    acc->balance -= amount;
    if (account_add_transaction(acc, "Withdrawal", amount, acc->balance) != 0) {
        acc->balance += amount;
        return -4;
    }
    return 0;
}

int bank_delete_account(BankSystem *bank, const char *account_number, const char *pin) {
    int idx = bank_authenticate(bank, account_number, pin);
    if (idx < 0) return -1;

    free(bank->accounts[idx].transactions);
    bank->accounts[idx].transactions = NULL;

    for (size_t i = (size_t)idx; i + 1 < bank->count; i++) {
        bank->accounts[i] = bank->accounts[i + 1];
    }
    bank->count--;
    return 0;
}

/* ==================== Interactive CLI Handlers ==================== */

void display_main_menu(void) {
    printf("\n");
    printf("+----------------------------------+\n");
    printf("|     Banking Management Menu      |\n");
    printf("|----------------------------------|\n");
    printf("| 1. Create New Account            |\n");
    printf("| 2. Update Account Details        |\n");
    printf("| 3. Delete Account                |\n");
    printf("| 4. View An Account's Details     |\n");
    printf("| 5. Deposit Money                 |\n");
    printf("| 6. Withdraw Money                |\n");
    printf("| 7. View All Account Details      |\n");
    printf("| 8. Transaction History           |\n");
    printf("| 9. Save The Account Details      |\n");
    printf("| 0. Exit                          |\n");
    printf("+----------------------------------+\n");
}

void display_update_menu(void) {
    printf("\n");
    printf("+----------------------------------+\n");
    printf("|       Update Account Menu        |\n");
    printf("|----------------------------------|\n");
    printf("| 1. Update Customer Name          |\n");
    printf("| 2. Update Address                |\n");
    printf("| 3. Update Phone Number           |\n");
    printf("| 4. Update Email                  |\n");
    printf("| 5. Update Date of Birth          |\n");
    printf("| 6. Update Account Type           |\n");
    printf("| 0. Return to Main Menu           |\n");
    printf("+----------------------------------+\n");
}

void display_account_details(const Account *acc, int reveal_pin) {
    if (!acc) return;
    printf("\n--------------------------------------------------\n");
    printf("  Account Number       : %s\n", acc->account_number);
    printf("  Customer Name        : %s\n", acc->name);
    printf("  Account Type         : %s\n", account_type_to_string(acc->type));
    printf("  Available Balance    : %.2f\n", acc->balance);
    printf("  Date of Birth        : %s\n", acc->dob);
    printf("  Contact Number       : %s\n", acc->phone);
    printf("  Email Address        : %s\n", acc->email);
    printf("  Residential Address  : %s\n", acc->address);
    printf("  Account Opening Date : %s\n", acc->opening_date);
    printf("  Account PIN          : %s\n", reveal_pin ? acc->pin : "****");
    printf("--------------------------------------------------\n");
}

static int prompt_authenticate(const BankSystem *bank, char *acc_num_out, char *pin_out) {
    char acc_num[ACC_NUM_LEN + 16];
    char pin[PIN_LEN + 16];

    if (!read_line("Enter 16-digit Account Number: ", acc_num, sizeof(acc_num))) {
        return -1;
    }
    if (!read_line("Enter 4-digit Account PIN: ", pin, sizeof(pin))) {
        return -1;
    }

    int idx = bank_authenticate(bank, acc_num, pin);
    if (idx < 0) {
        printf("\nAuthentication denied: Invalid account number or PIN.\n");
        return -1;
    }
    if (acc_num_out) snprintf(acc_num_out, ACC_NUM_LEN, "%s", bank->accounts[idx].account_number);
    if (pin_out) snprintf(pin_out, PIN_LEN, "%s", bank->accounts[idx].pin);
    return idx;
}

void handle_create_account(BankSystem *bank) {
    char name[MAX_NAME_LEN];
    char address[MAX_ADDR_LEN];
    char phone[MAX_PHONE_LEN];
    char email[MAX_EMAIL_LEN];
    char dob[DATE_LEN + 16];
    int acc_type = 0;
    double initial_deposit = 0.0;

    printf("\n=== Create New Account ===\n");

    while (1) {
        if (!read_line("Enter Customer Name: ", name, sizeof(name))) return;
        if (is_non_empty(name)) break;
        printf("Customer name cannot be empty.\n");
    }

    while (1) {
        if (!read_line("Enter Residential Address: ", address, sizeof(address))) return;
        if (is_non_empty(address)) break;
        printf("Address cannot be empty.\n");
    }

    while (1) {
        if (!read_line("Enter Contact Number (7-15 digits): ", phone, sizeof(phone))) return;
        if (is_valid_phone(phone)) break;
        printf("Invalid contact number. Please enter 7 to 15 digits.\n");
    }

    while (1) {
        if (!read_line("Enter Email Address: ", email, sizeof(email))) return;
        if (is_valid_email(email)) break;
        printf("Invalid email address format (e.g., user@example.com).\n");
    }

    while (1) {
        printf("Select Account Type:\n");
        printf("  1. Savings Account\n");
        printf("  2. Current Account\n");
        if (read_int("Enter choice (1 or 2): ", &acc_type) &&
            (acc_type == ACCOUNT_SAVINGS || acc_type == ACCOUNT_CURRENT)) {
            break;
        }
        printf("Invalid account type selection. Please choose 1 or 2.\n");
    }

    while (1) {
        if (!read_line("Enter Date of Birth (DD/MM/YYYY): ", dob, sizeof(dob))) return;
        if (is_valid_date(dob)) break;
        printf("Invalid date format. Please use DD/MM/YYYY.\n");
    }

    while (1) {
        printf("Minimum opening balance is %.2f.\n", MIN_OPENING_BAL);
        if (read_double("Enter Initial Deposit Amount: ", &initial_deposit) &&
            initial_deposit >= MIN_OPENING_BAL) {
            break;
        }
        printf("Invalid amount. Initial deposit must be at least %.2f.\n", MIN_OPENING_BAL);
    }

    Account *created = NULL;
    int rc = bank_create_account(bank, name, address, phone, email, dob, acc_type, initial_deposit, &created);
    if (rc != 0 || !created) {
        printf("\nError: Failed to create account (code %d).\n", rc);
        return;
    }

    printf("\nAccount created successfully! Please save your Account Number and PIN.\n");
    display_account_details(created, 1);
}

void handle_update_account(BankSystem *bank) {
    printf("\n=== Update Account Details ===\n");
    int idx = prompt_authenticate(bank, NULL, NULL);
    if (idx < 0) return;

    Account *acc = &bank->accounts[idx];
    int choice = -1;

    while (1) {
        display_update_menu();
        if (!read_int("Select an option: ", &choice)) {
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        if (choice == 0) {
            printf("Returning to Main Menu...\n");
            return;
        }

        switch (choice) {
            case 1: {
                char new_name[MAX_NAME_LEN];
                if (read_line("Enter New Customer Name: ", new_name, sizeof(new_name)) &&
                    is_non_empty(new_name)) {
                    strncpy(acc->name, new_name, MAX_NAME_LEN - 1);
                    acc->name[MAX_NAME_LEN - 1] = '\0';
                    printf("Customer name updated successfully.\n");
                } else {
                    printf("Invalid name. Update canceled.\n");
                }
                break;
            }
            case 2: {
                char new_addr[MAX_ADDR_LEN];
                if (read_line("Enter New Residential Address: ", new_addr, sizeof(new_addr)) &&
                    is_non_empty(new_addr)) {
                    strncpy(acc->address, new_addr, MAX_ADDR_LEN - 1);
                    acc->address[MAX_ADDR_LEN - 1] = '\0';
                    printf("Residential address updated successfully.\n");
                } else {
                    printf("Invalid address. Update canceled.\n");
                }
                break;
            }
            case 3: {
                char new_phone[MAX_PHONE_LEN];
                if (read_line("Enter New Contact Number: ", new_phone, sizeof(new_phone)) &&
                    is_valid_phone(new_phone)) {
                    strncpy(acc->phone, new_phone, MAX_PHONE_LEN - 1);
                    acc->phone[MAX_PHONE_LEN - 1] = '\0';
                    printf("Phone number updated successfully.\n");
                } else {
                    printf("Invalid phone number. Update canceled.\n");
                }
                break;
            }
            case 4: {
                char new_email[MAX_EMAIL_LEN];
                if (read_line("Enter New Email Address: ", new_email, sizeof(new_email)) &&
                    is_valid_email(new_email)) {
                    strncpy(acc->email, new_email, MAX_EMAIL_LEN - 1);
                    acc->email[MAX_EMAIL_LEN - 1] = '\0';
                    printf("Email address updated successfully.\n");
                } else {
                    printf("Invalid email address. Update canceled.\n");
                }
                break;
            }
            case 5: {
                char new_dob[DATE_LEN + 16];
                if (read_line("Enter New Date of Birth (DD/MM/YYYY): ", new_dob, sizeof(new_dob)) &&
                    is_valid_date(new_dob)) {
                    strncpy(acc->dob, new_dob, DATE_LEN - 1);
                    acc->dob[DATE_LEN - 1] = '\0';
                    printf("Date of birth updated successfully.\n");
                } else {
                    printf("Invalid date format (expected DD/MM/YYYY). Update canceled.\n");
                }
                break;
            }
            case 6: {
                int new_type = 0;
                printf("Select New Account Type (1. Savings Account, 2. Current Account): ");
                if (read_int("", &new_type) &&
                    (new_type == ACCOUNT_SAVINGS || new_type == ACCOUNT_CURRENT)) {
                    acc->type = (AccountType)new_type;
                    printf("Account type updated to %s successfully.\n", account_type_to_string(acc->type));
                } else {
                    printf("Invalid account type selection. Update canceled.\n");
                }
                break;
            }
            default:
                printf("Invalid option. Please choose between 0 and 6.\n");
                break;
        }
    }
}

void handle_delete_account(BankSystem *bank) {
    printf("\n=== Delete Account ===\n");
    char acc_num[ACC_NUM_LEN] = {0};
    char pin[PIN_LEN] = {0};
    int idx = prompt_authenticate(bank, acc_num, pin);
    if (idx < 0) return;

    display_account_details(&bank->accounts[idx], 0);
    printf("WARNING: Deleting this account will also remove its transaction history.\n");
    if (read_confirmation("Are you sure you want to delete this account? (Y/N): ")) {
        if (bank_delete_account(bank, acc_num, pin) == 0) {
            printf("Account and associated transaction history deleted successfully.\n");
        } else {
            printf("Error: Could not delete account.\n");
        }
    } else {
        printf("Account deletion canceled.\n");
    }
}

void handle_view_account(const BankSystem *bank) {
    printf("\n=== View Account Details ===\n");
    int idx = prompt_authenticate(bank, NULL, NULL);
    if (idx < 0) return;

    display_account_details(&bank->accounts[idx], 0);
}

void handle_deposit_money(BankSystem *bank) {
    printf("\n=== Deposit Money ===\n");
    char acc_num[ACC_NUM_LEN] = {0};
    char pin[PIN_LEN] = {0};
    int idx = prompt_authenticate(bank, acc_num, pin);
    if (idx < 0) return;

    double amount = 0.0;
    if (!read_double("Enter Deposit Amount: ", &amount)) {
        printf("Invalid deposit amount.\n");
        return;
    }

    int rc = bank_deposit(bank, acc_num, pin, amount);
    if (rc == -2) {
        printf("Invalid deposit amount. Amount must be greater than zero.\n");
        return;
    }
    if (rc != 0) {
        printf("Deposit failed.\n");
        return;
    }

    printf("Deposit successful! Updated Balance: %.2f\n", bank->accounts[idx].balance);
}

void handle_withdraw_money(BankSystem *bank) {
    printf("\n=== Withdraw Money ===\n");
    char acc_num[ACC_NUM_LEN] = {0};
    char pin[PIN_LEN] = {0};
    int idx = prompt_authenticate(bank, acc_num, pin);
    if (idx < 0) return;

    double amount = 0.0;
    if (!read_double("Enter Withdrawal Amount: ", &amount)) {
        printf("Invalid withdrawal amount.\n");
        return;
    }

    int rc = bank_withdraw(bank, acc_num, pin, amount);
    if (rc == -2) {
        printf("Invalid withdrawal amount. Amount must be greater than zero.\n");
        return;
    }
    if (rc == -3) {
        printf("Insufficient balance! Available Balance: %.2f\n", bank->accounts[idx].balance);
        return;
    }
    if (rc != 0) {
        printf("Withdrawal failed.\n");
        return;
    }

    printf("Withdrawal successful! Remaining Balance: %.2f\n", bank->accounts[idx].balance);
}

void handle_view_all_accounts(const BankSystem *bank) {
    printf("\n=== All Registered Customer Accounts ===\n");
    if (!bank || bank->count == 0) {
        printf("No customer account records found.\n");
        return;
    }

    printf("Total Accounts: %zu\n", bank->count);
    for (size_t i = 0; i < bank->count; i++) {
        printf("\n[Account #%zu]", i + 1);
        display_account_details(&bank->accounts[i], 0);
    }
}

void handle_transaction_history(const BankSystem *bank) {
    printf("\n=== Transaction History ===\n");
    int idx = prompt_authenticate(bank, NULL, NULL);
    if (idx < 0) return;

    const Account *acc = &bank->accounts[idx];
    printf("\nAccount: %s (%s)\n", acc->account_number, acc->name);
    if (acc->transaction_count == 0) {
        printf("No transactions recorded for this account.\n");
        return;
    }

    printf("+----------------+--------------+--------------+--------------+---------------------+\n");
    printf("| Transaction ID | Type         | Amount       | Balance      | Date and Time       |\n");
    printf("+----------------+--------------+--------------+--------------+---------------------+\n");
    for (size_t i = 0; i < acc->transaction_count; i++) {
        const Transaction *t = &acc->transactions[i];
        printf("| %-14s | %-12s | %12.2f | %12.2f | %-19s |\n",
               t->transaction_id, t->type, t->amount, t->balance_after, t->date_time);
    }
    printf("+----------------+--------------+--------------+--------------+---------------------+\n");
}

void handle_save_accounts(const BankSystem *bank, const char *filename) {
    if (storage_save(bank, filename) == 0) {
        printf("\nAccount details saved successfully to '%s'.\n", filename);
    } else {
        printf("\nError: Failed to save account details to '%s'.\n", filename);
    }
}
