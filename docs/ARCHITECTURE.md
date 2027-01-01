# Architecture & Viva Reference Guide

## 1. Modular Design

The codebase separates concerns into four focused C modules:

1. **`main.c`**: Seeds the PRNG, initializes `BankSystem`, loads `customersDetails.dat`, runs the main menu loop, and triggers auto-save + memory cleanup on exit.
2. **`banking.c`**: Implements core banking logic (`bank_create_account`, `bank_authenticate`, `bank_deposit`, `bank_withdraw`, `bank_delete_account`) cleanly separated from interactive CLI handlers (`handle_*`), enabling automated unit testing without console I/O.
3. **`storage.c`**: Serializes and deserializes accounts and variable-length transaction arrays into `customersDetails.dat` using a versioned binary header (`magic = "BNKS"`, `version = 1`).
4. **`utils.c`**: Provides safe `fgets`-based input parsing (`read_line`, `read_int`, `read_double`, `read_confirmation`), input validation (leap-year-aware `DD/MM/YYYY` dates, phone numbers, email addresses), timestamp formatting, and random 16-digit account number / 4-digit PIN / 9-digit transaction ID generators.

## 2. Memory Management

- `BankSystem` maintains a dynamically resized array of `Account` structs (`realloc` doubling strategy).
- Each `Account` owns a dynamically resized array of `Transaction` structs.
- Deleting an account frees its `transactions` array and compacts the accounts array.
- `bank_free()` releases every transaction array and the accounts array before program exit, preventing memory leaks.

## 3. Binary File Format (`customersDetails.dat`)

```text
[ FileHeader: magic (4B) | version (4B) | account_count (8B) ]
  └── Repeated account_count times:
      [ AccountRecord: fixed-size metadata + transaction_count (8B) ]
      [ Transaction[0] .. Transaction[transaction_count - 1] ]
```

Using a fixed `AccountRecord` without raw pointers ensures the binary file can be safely reloaded across sessions.

## 4. Common Viva Questions & Answers

- **Why use `fgets` + `strtol`/`strtod` instead of `scanf`?**
  `scanf` leaves trailing newlines in `stdin` and can loop infinitely on malformed input. `fgets` consumes the full line safely and prevents buffer overflows.
- **How is PIN security handled?**
  The 4-digit PIN is shown only once immediately after account creation. All subsequent views mask the PIN as `****`, and all sensitive operations (update, delete, view, deposit, withdraw, history) require matching account number + PIN.
- **Why not write the `Account` struct directly with `fwrite`?**
  `Account` contains a `Transaction *transactions` pointer. Writing raw pointer addresses to disk would produce invalid memory addresses when reloaded. Instead, `storage.c` writes a pointer-free `AccountRecord` followed by the `Transaction` array elements.
- **How are account numbers and transaction IDs guaranteed unique?**
  Newly generated 16-digit account numbers and 9-digit transaction IDs are checked against existing records in a loop before assignment.
