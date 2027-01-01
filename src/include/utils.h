#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

/* Safe console input helpers */
int read_line(const char *prompt, char *buffer, size_t size);
int read_int(const char *prompt, int *out_value);
int read_double(const char *prompt, double *out_value);
int read_confirmation(const char *prompt);

/* Validation helpers */
int is_valid_date(const char *date_str);
int is_valid_phone(const char *phone);
int is_valid_email(const char *email);
int is_non_empty(const char *str);

/* Date/time formatting */
void get_current_date(char *buffer, size_t size);
void get_current_datetime(char *buffer, size_t size);

/* Random credential/ID generation */
void generate_account_number(char *buffer, size_t size);
void generate_pin(char *buffer, size_t size);
void generate_transaction_id(char *buffer, size_t size);

#endif /* UTILS_H */
