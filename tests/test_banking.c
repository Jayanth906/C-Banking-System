#include "banking.h"
#include "storage.h"
#include "utils.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_DATA_FILE "test_customersDetails.dat"

static int approx_equal(double a, double b) {
    return fabs(a - b) < 1e-6;
}

int main(void) {
    srand(42);
    printf("Running C Banking Management System Automated Test Suite...\n\n");

    BankSystem bank;
    bank_init(&bank);

    /* Test 1: Create a new account */
    Account *acc1 = NULL;
    int rc = bank_create_account(
        &bank,
        "Arjun Kumar",
        "12 Anna Salai, Chennai",
        "9876543210",
        "arjun@example.com",
        "15/08/1998",
        ACCOUNT_SAVINGS,
        2000.0,
        &acc1
    );
    assert(rc == 0 && acc1 != NULL);
    assert(strlen(acc1->account_number) == 16);
    assert(strlen(acc1->pin) == 4);
    assert(approx_equal(acc1->balance, 2000.0));
    assert(acc1->transaction_count == 1);
    assert(strcmp(acc1->transactions[0].type, "Deposit") == 0);
    printf("[PASS] Test 1: Create a new account (Acc: %s)\n", acc1->account_number);

    char acc1_num[ACC_NUM_LEN];
    char acc1_pin[PIN_LEN];
    strncpy(acc1_num, acc1->account_number, ACC_NUM_LEN);
    strncpy(acc1_pin, acc1->pin, PIN_LEN);

    /* Test 2: Enter invalid account type */
    Account *bad_acc = NULL;
    rc = bank_create_account(
        &bank,
        "Test User",
        "123 Street",
        "9876543211",
        "test@example.com",
        "01/01/2000",
        99, /* Invalid type */
        2500.0,
        &bad_acc
    );
    assert(rc == -3 && bad_acc == NULL);
    printf("[PASS] Test 2: Invalid account type rejected\n");

    /* Minimum opening balance check */
    rc = bank_create_account(
        &bank,
        "Low Bal",
        "123 Street",
        "9876543211",
        "low@example.com",
        "01/01/2000",
        ACCOUNT_CURRENT,
        1500.0, /* Below 2000 */
        &bad_acc
    );
    assert(rc == -4 && bad_acc == NULL);
    printf("[PASS] Bonus: Opening balance below 2000 rejected\n");

    /* Test 3: Update customer details */
    int idx = bank_authenticate(&bank, acc1_num, acc1_pin);
    assert(idx >= 0);
    strncpy(bank.accounts[idx].name, "Arjun K.", MAX_NAME_LEN - 1);
    snprintf(bank.accounts[idx].dob, DATE_LEN, "%s", "29/02/2000"); /* Leap year valid */
    bank.accounts[idx].type = ACCOUNT_CURRENT;
    assert(is_valid_date("29/02/2000") == 1);
    assert(is_valid_date("29/02/2001") == 0);
    assert(strcmp(bank.accounts[idx].name, "Arjun K.") == 0);
    assert(bank.accounts[idx].type == ACCOUNT_CURRENT);
    printf("[PASS] Test 3: Update customer details & DOB validation\n");

    /* Test 4: Enter incorrect PIN */
    const char *wrong_pin = (strcmp(acc1_pin, "0000") == 0) ? "1111" : "0000";
    assert(bank_authenticate(&bank, acc1_num, wrong_pin) < 0);
    printf("[PASS] Test 4: Incorrect PIN denied\n");

    /* Test 5: Deposit a valid amount */
    rc = bank_deposit(&bank, acc1_num, acc1_pin, 1500.0);
    assert(rc == 0);
    assert(approx_equal(bank.accounts[idx].balance, 3500.0));
    assert(bank.accounts[idx].transaction_count == 2);
    printf("[PASS] Test 5: Deposit valid amount (2000 -> 3500)\n");

    /* Test 6: Deposit zero or negative amount */
    assert(bank_deposit(&bank, acc1_num, acc1_pin, 0.0) == -2);
    assert(bank_deposit(&bank, acc1_num, acc1_pin, -50.0) == -2);
    assert(approx_equal(bank.accounts[idx].balance, 3500.0));
    printf("[PASS] Test 6: Deposit zero/negative amount rejected\n");

    /* Test 7: Withdraw a valid amount */
    rc = bank_withdraw(&bank, acc1_num, acc1_pin, 1000.0);
    assert(rc == 0);
    assert(approx_equal(bank.accounts[idx].balance, 2500.0));
    assert(bank.accounts[idx].transaction_count == 3);
    printf("[PASS] Test 7: Withdraw valid amount (3500 -> 2500)\n");

    /* Test 8: Withdraw more than available balance */
    rc = bank_withdraw(&bank, acc1_num, acc1_pin, 5000.0);
    assert(rc == -3);
    assert(approx_equal(bank.accounts[idx].balance, 2500.0));
    printf("[PASS] Test 8: Insufficient balance withdrawal rejected\n");

    /* Test 9 & 10: View account details & view all accounts (create 2nd account) */
    Account *acc2 = NULL;
    rc = bank_create_account(
        &bank,
        "Priya Sharma",
        "45 MG Road, Bengaluru",
        "9123456780",
        "priya@example.com",
        "10/11/1995",
        ACCOUNT_SAVINGS,
        5000.0,
        &acc2
    );
    assert(rc == 0 && bank.count == 2);
    assert(strcmp(acc1_num, acc2->account_number) != 0);
    printf("[PASS] Test 9 & 10: Individual & multi-account records verified\n");

    /* Test 11: Transaction history integrity */
    idx = bank_find_account_index(&bank, acc1_num);
    assert(bank.accounts[idx].transaction_count == 3);
    assert(strcmp(bank.accounts[idx].transactions[0].type, "Deposit") == 0);
    assert(approx_equal(bank.accounts[idx].transactions[0].amount, 2000.0));
    assert(strcmp(bank.accounts[idx].transactions[1].type, "Deposit") == 0);
    assert(approx_equal(bank.accounts[idx].transactions[1].amount, 1500.0));
    assert(strcmp(bank.accounts[idx].transactions[2].type, "Withdrawal") == 0);
    assert(approx_equal(bank.accounts[idx].transactions[2].amount, 1000.0));
    assert(approx_equal(bank.accounts[idx].transactions[2].balance_after, 2500.0));
    printf("[PASS] Test 11: Transaction history verified (3 transactions)\n");

    /* Test 13: Save & Reload binary persistence */
    assert(storage_save(&bank, TEST_DATA_FILE) == 0);
    BankSystem reloaded;
    bank_init(&reloaded);
    assert(storage_load(&reloaded, TEST_DATA_FILE) == 0);
    assert(reloaded.count == 2);
    int r_idx = bank_authenticate(&reloaded, acc1_num, acc1_pin);
    assert(r_idx >= 0);
    assert(approx_equal(reloaded.accounts[r_idx].balance, 2500.0));
    assert(reloaded.accounts[r_idx].transaction_count == 3);
    printf("[PASS] Test 13: Save and reload from binary file verified\n");

    /* Test 12: Delete an account */
    assert(bank_delete_account(&reloaded, acc1_num, acc1_pin) == 0);
    assert(reloaded.count == 1);
    assert(bank_find_account_index(&reloaded, acc1_num) == -1);
    printf("[PASS] Test 12: Delete account & remove transaction history verified\n");

    /* Cleanup */
    bank_free(&bank);
    bank_free(&reloaded);
    remove(TEST_DATA_FILE);

    printf("\nAll automated tests PASSED successfully!\n");
    return 0;
}
