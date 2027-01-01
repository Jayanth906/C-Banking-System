#include "utils.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void trim_whitespace(char *str) {
    if (!str) return;
    size_t len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[--len] = '\0';
    }
    char *start = str;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }
}

int read_line(const char *prompt, char *buffer, size_t size) {
    if (!buffer || size == 0) return 0;
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }
    if (!fgets(buffer, (int)size, stdin)) {
        return 0;
    }
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* discard remainder of long line */
        }
    }
    trim_whitespace(buffer);
    return 1;
}

int read_int(const char *prompt, int *out_value) {
    char buf[64];
    if (!read_line(prompt, buf, sizeof(buf))) {
        return 0;
    }
    if (buf[0] == '\0') {
        return 0;
    }
    char *endptr = NULL;
    errno = 0;
    long val = strtol(buf, &endptr, 10);
    if (errno != 0 || endptr == buf || *endptr != '\0') {
        return 0;
    }
    *out_value = (int)val;
    return 1;
}

int read_double(const char *prompt, double *out_value) {
    char buf[64];
    if (!read_line(prompt, buf, sizeof(buf))) {
        return 0;
    }
    if (buf[0] == '\0') {
        return 0;
    }
    char *endptr = NULL;
    errno = 0;
    double val = strtod(buf, &endptr);
    if (errno != 0 || endptr == buf || *endptr != '\0') {
        return 0;
    }
    *out_value = val;
    return 1;
}

int read_confirmation(const char *prompt) {
    char buf[16];
    while (1) {
        if (!read_line(prompt, buf, sizeof(buf))) {
            return 0;
        }
        if (strlen(buf) == 1) {
            char c = (char)toupper((unsigned char)buf[0]);
            if (c == 'Y') return 1;
            if (c == 'N') return 0;
        }
        printf("Invalid input. Please enter Y or N.\n");
    }
}

int is_non_empty(const char *str) {
    if (!str) return 0;
    while (*str) {
        if (!isspace((unsigned char)*str)) return 1;
        str++;
    }
    return 0;
}

static int is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int is_valid_date(const char *date_str) {
    if (!date_str || strlen(date_str) != 10) return 0;
    if (date_str[2] != '/' || date_str[5] != '/') return 0;

    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) continue;
        if (!isdigit((unsigned char)date_str[i])) return 0;
    }

    int day = (date_str[0] - '0') * 10 + (date_str[1] - '0');
    int month = (date_str[3] - '0') * 10 + (date_str[4] - '0');
    int year = (date_str[6] - '0') * 1000 + (date_str[7] - '0') * 100 +
               (date_str[8] - '0') * 10 + (date_str[9] - '0');

    if (year < 1900 || year > 2100) return 0;
    if (month < 1 || month > 12) return 0;

    int days_in_month[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && is_leap_year(year)) {
        days_in_month[2] = 29;
    }
    return day >= 1 && day <= days_in_month[month];
}

int is_valid_phone(const char *phone) {
    if (!phone) return 0;
    size_t len = strlen(phone);
    if (len < 7 || len > 15) return 0;
    size_t start = (phone[0] == '+') ? 1 : 0;
    if (len - start < 7) return 0;
    for (size_t i = start; i < len; i++) {
        if (!isdigit((unsigned char)phone[i])) return 0;
    }
    return 1;
}

int is_valid_email(const char *email) {
    if (!email) return 0;
    const char *at = strchr(email, '@');
    if (!at || at == email) return 0;
    const char *dot = strchr(at + 1, '.');
    if (!dot || dot == at + 1 || *(dot + 1) == '\0') return 0;
    for (const char *p = email; *p; p++) {
        if (isspace((unsigned char)*p)) return 0;
    }
    return 1;
}

void get_current_date(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    if (tm_info) {
        strftime(buffer, size, "%d/%m/%Y", tm_info);
    } else if (size > 0) {
        buffer[0] = '\0';
    }
}

void get_current_datetime(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    if (tm_info) {
        strftime(buffer, size, "%d/%m/%Y %H:%M:%S", tm_info);
    } else if (size > 0) {
        buffer[0] = '\0';
    }
}

void generate_account_number(char *buffer, size_t size) {
    if (!buffer || size < 17) return;
    buffer[0] = (char)('1' + (rand() % 9)); /* Avoid leading zero */
    for (int i = 1; i < 16; i++) {
        buffer[i] = (char)('0' + (rand() % 10));
    }
    buffer[16] = '\0';
}

void generate_pin(char *buffer, size_t size) {
    if (!buffer || size < 5) return;
    int pin = 1000 + (rand() % 9000);
    snprintf(buffer, size, "%04d", pin);
}

void generate_transaction_id(char *buffer, size_t size) {
    if (!buffer || size < 10) return;
    buffer[0] = (char)('1' + (rand() % 9));
    for (int i = 1; i < 9; i++) {
        buffer[i] = (char)('0' + (rand() % 10));
    }
    buffer[9] = '\0';
}
