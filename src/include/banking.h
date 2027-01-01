#ifndef BANKING_H
#define BANKING_H

#include <stddef.h>

#define MAX_NAME_LEN      100
#define MAX_ADDR_LEN      200
#define MAX_PHONE_LEN     20
#define MAX_EMAIL_LEN     100
#define ACC_NUM_LEN       17  /* 16 digits + null terminator */
#define PIN_LEN           5   /* 4 digits + null terminator */
#define DATE_LEN          11  /* DD/MM/YYYY + null terminator */
#define DATETIME_LEN      20  /* DD/MM/YYYY HH:MM:SS + null terminator */
#define TXN_ID_LEN        10  /* 9 digits + null terminator */
#define TXN_TYPE_LEN      16  /* "Deposit" or "Withdrawal" */

#define MIN_OPENING_BAL   2000.0
#define DATA_FILENAME     "customersDetails.dat"

typedef enum {
    ACCOUNT_SAVINGS = 1,
    ACCOUNT_CURRENT = 2
} AccountType;

typedef struct {
    char transaction_id[TXN_ID_LEN];
    char type[TXN_TYPE_LEN];
    double amount;
    double balance_after;
    char date_time[DATETIME_LEN];
} Transaction;

typedef struct {
    char account_number[ACC_NUM_LEN];
    char pin[PIN_LEN];
    char name[MAX_NAME_LEN];
    char address[MAX_ADDR_LEN];
    char phone[MAX_PHONE_LEN];
    char email[MAX_EMAIL_LEN];
    char dob[DATE_LEN];
    char opening_date[DATE_LEN];
    AccountType type;
    double balance;
    Transaction *transactions;
    size_t transaction_count;
    size_t transaction_capacity;
} Account;

typedef struct {
    Account *accounts;
    size_t count;
    size_t capacity;
} BankSystem;

/* Lifecycle */
void bank_init(BankSystem *bank);
void bank_free(BankSystem *bank);

/* Core business logic (testable independently of CLI I/O) */
int bank_find_account_index(const BankSystem *bank, const char *account_number);
int bank_authenticate(const BankSystem *bank, const char *account_number, const char *pin);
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
);
int bank_deposit(BankSystem *bank, const char *account_number, const char *pin, double amount);
int bank_withdraw(BankSystem *bank, const char *account_number, const char *pin, double amount);
int bank_delete_account(BankSystem *bank, const char *account_number, const char *pin);
const char *account_type_to_string(AccountType type);

/* Interactive CLI Menu Handlers */
void display_main_menu(void);
void display_update_menu(void);
void display_account_details(const Account *acc, int reveal_pin);

void handle_create_account(BankSystem *bank);
void handle_update_account(BankSystem *bank);
void handle_delete_account(BankSystem *bank);
void handle_view_account(const BankSystem *bank);
void handle_deposit_money(BankSystem *bank);
void handle_withdraw_money(BankSystem *bank);
void handle_view_all_accounts(const BankSystem *bank);
void handle_transaction_history(const BankSystem *bank);
void handle_save_accounts(const BankSystem *bank, const char *filename);

#endif /* BANKING_H */
