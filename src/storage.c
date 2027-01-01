#include "storage.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STORAGE_MAGIC   0x424E4B53u /* "BNKS" */
#define STORAGE_VERSION 1u

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint64_t account_count;
} FileHeader;

typedef struct {
    char account_number[ACC_NUM_LEN];
    char pin[PIN_LEN];
    char name[MAX_NAME_LEN];
    char address[MAX_ADDR_LEN];
    char phone[MAX_PHONE_LEN];
    char email[MAX_EMAIL_LEN];
    char dob[DATE_LEN];
    char opening_date[DATE_LEN];
    int32_t type;
    double balance;
    uint64_t transaction_count;
} AccountRecord;

int storage_save(const BankSystem *bank, const char *filename) {
    if (!bank || !filename) return -1;

    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        return -1;
    }

    FileHeader header;
    header.magic = STORAGE_MAGIC;
    header.version = STORAGE_VERSION;
    header.account_count = (uint64_t)bank->count;

    if (fwrite(&header, sizeof(header), 1, fp) != 1) {
        fclose(fp);
        return -1;
    }

    for (size_t i = 0; i < bank->count; i++) {
        const Account *acc = &bank->accounts[i];
        AccountRecord rec;
        memset(&rec, 0, sizeof(rec));

        snprintf(rec.account_number, sizeof(rec.account_number), "%s", acc->account_number);
        snprintf(rec.pin, sizeof(rec.pin), "%s", acc->pin);
        snprintf(rec.name, sizeof(rec.name), "%s", acc->name);
        snprintf(rec.address, sizeof(rec.address), "%s", acc->address);
        snprintf(rec.phone, sizeof(rec.phone), "%s", acc->phone);
        snprintf(rec.email, sizeof(rec.email), "%s", acc->email);
        snprintf(rec.dob, sizeof(rec.dob), "%s", acc->dob);
        snprintf(rec.opening_date, sizeof(rec.opening_date), "%s", acc->opening_date);
        rec.type = (int32_t)acc->type;
        rec.balance = acc->balance;
        rec.transaction_count = (uint64_t)acc->transaction_count;

        if (fwrite(&rec, sizeof(rec), 1, fp) != 1) {
            fclose(fp);
            return -1;
        }

        if (acc->transaction_count > 0) {
            if (fwrite(acc->transactions, sizeof(Transaction), acc->transaction_count, fp) !=
                acc->transaction_count) {
                fclose(fp);
                return -1;
            }
        }
    }

    if (fclose(fp) != 0) {
        return -1;
    }
    return 0;
}

int storage_load(BankSystem *bank, const char *filename) {
    if (!bank || !filename) return -1;

    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        /* First run: data file does not exist yet */
        return 0;
    }

    FileHeader header;
    if (fread(&header, sizeof(header), 1, fp) != 1) {
        fclose(fp);
        return -1;
    }

    if (header.magic != STORAGE_MAGIC || header.version != STORAGE_VERSION) {
        fclose(fp);
        return -1;
    }

    bank_free(bank);
    bank_init(bank);

    if (header.account_count == 0) {
        fclose(fp);
        return 0;
    }

    bank->accounts = (Account *)calloc((size_t)header.account_count, sizeof(Account));
    if (!bank->accounts) {
        fclose(fp);
        return -1;
    }
    bank->capacity = (size_t)header.account_count;

    for (uint64_t i = 0; i < header.account_count; i++) {
        AccountRecord rec;
        if (fread(&rec, sizeof(rec), 1, fp) != 1) {
            bank_free(bank);
            fclose(fp);
            return -1;
        }

        Account *acc = &bank->accounts[i];
        snprintf(acc->account_number, sizeof(acc->account_number), "%s", rec.account_number);
        snprintf(acc->pin, sizeof(acc->pin), "%s", rec.pin);
        snprintf(acc->name, sizeof(acc->name), "%s", rec.name);
        snprintf(acc->address, sizeof(acc->address), "%s", rec.address);
        snprintf(acc->phone, sizeof(acc->phone), "%s", rec.phone);
        snprintf(acc->email, sizeof(acc->email), "%s", rec.email);
        snprintf(acc->dob, sizeof(acc->dob), "%s", rec.dob);
        snprintf(acc->opening_date, sizeof(acc->opening_date), "%s", rec.opening_date);
        acc->type = (rec.type == ACCOUNT_CURRENT) ? ACCOUNT_CURRENT : ACCOUNT_SAVINGS;
        acc->balance = rec.balance;
        acc->transaction_count = 0;
        acc->transaction_capacity = 0;
        acc->transactions = NULL;

        if (rec.transaction_count > 0) {
            acc->transactions = (Transaction *)calloc((size_t)rec.transaction_count, sizeof(Transaction));
            if (!acc->transactions) {
                bank_free(bank);
                fclose(fp);
                return -1;
            }
            if (fread(acc->transactions, sizeof(Transaction), (size_t)rec.transaction_count, fp) !=
                (size_t)rec.transaction_count) {
                free(acc->transactions);
                acc->transactions = NULL;
                bank_free(bank);
                fclose(fp);
                return -1;
            }
            acc->transaction_count = (size_t)rec.transaction_count;
            acc->transaction_capacity = (size_t)rec.transaction_count;
        }
        bank->count++;
    }

    fclose(fp);
    return 0;
}
