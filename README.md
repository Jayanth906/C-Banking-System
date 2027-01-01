# C Banking Management System

A modular, console-based Banking Management System written in standard C (`C11`) with 4-digit PIN authentication, full CRUD account management, deposit/withdrawal processing, transaction history tracking, and binary file persistence (`customersDetails.dat`).

## Features

- **Create New Account**: Collects customer details, validates inputs (email, phone, `DD/MM/YYYY` date of birth, account type, minimum opening balance of `2000`), generates a unique 16-digit account number and 4-digit PIN, and logs the opening deposit.
- **Update Account Details**: PIN-protected submenu to update Customer Name, Residential Address, Phone Number, Email, Date of Birth (`DD/MM/YYYY`), or Account Type (`Savings Account` / `Current Account`).
- **Delete Account**: PIN-protected deletion with account preview and `Y/N` confirmation; removes both the account and its associated transaction history.
- **View Account Details**: PIN-protected display of all 10 account fields with the PIN masked (`****`).
- **Deposit & Withdraw Money**: PIN-protected transactions with validation (`amount > 0`, insufficient-balance protection on withdrawals) and real-time transaction logging.
- **View All Account Details**: Administrative overview listing all registered accounts with masked PINs.
- **Transaction History**: PIN-protected ledger displaying Transaction ID, Type (`Deposit` / `Withdrawal`), Amount, Balance After Transaction, and Date & Time.
- **Persistent Binary Storage**: Automatically loads `customersDetails.dat` on startup, supports manual saving (Option `9`), and auto-saves on exit (Option `0`).

## Hardware / Circuit Details

This is a **console-based software application** written in C; no external hardware or electronic circuit is required. It compiles and runs directly on Linux, macOS, or Windows (WSL / MinGW).

## Project Structure

```text
C-Banking-System/
├── include/
│   ├── banking.h          # Account, Transaction, BankSystem structs & APIs
│   ├── storage.h          # Binary persistence interface
│   └── utils.h            # Input helpers, validators, date/time & ID generators
├── src/
│   ├── main.c             # Application entry point & main menu loop
│   ├── banking.c          # Core banking logic & interactive CLI handlers
│   ├── storage.c          # Binary read/write for customersDetails.dat
│   └── utils.c            # Safe fgets input, leap-year DOB check, random generators
├── tests/
│   └── test_banking.c     # Automated test suite covering all 14 test scenarios
├── docs/
│   └── ARCHITECTURE.md    # System workflow, binary format, and viva prep notes
├── Makefile               # Build, run, test, and clean targets
├── .gitignore
├── LICENSE
└── README.md
```

## Software Requirements

| Component | Requirement |
| :--- | :--- |
| Programming Language | C (`C11`) |
| Compiler | GCC or Clang |
| Build Tool | GNU Make |
| Operating System | Linux, macOS, or Windows (WSL) |
| Interface | Command Line (Console) |
| Storage | Local Binary File (`customersDetails.dat`) |

## Build, Run, and Test

```bash
# 1. Compile the application
make

# 2. Run the Banking Management System
make run
# or directly:
./banking_system

# 3. Compile and run the automated test suite
make test

# 4. Clean build artifacts
make clean
```

## System Workflow

```text
START
  │
  ▼
Load Saved Data (customersDetails.dat)
  │
  ▼
Display Main Menu ◄──────────────────────┐
  │                                      │
  ▼                                      │
Select an Option (0-9)                   │
  ├── 1-4: Account Services              │
  ├── 5-8: Banking & Viewing Services    │
  ├── 9:   Save Data                     │
  └── 0:   Save Data ──► EXIT            │
  │                                      │
  ▼                                      │
Perform Selected Operation & Update ─────┘
```

## Main Menu

```text
+----------------------------------+
|     Banking Management Menu      |
|----------------------------------|
| 1. Create New Account            |
| 2. Update Account Details        |
| 3. Delete Account                |
| 4. View An Account's Details     |
| 5. Deposit Money                 |
| 6. Withdraw Money                |
| 7. View All Account Details      |
| 8. Transaction History           |
| 9. Save The Account Details      |
| 0. Exit                          |
+----------------------------------+
```

## Test Scenarios Covered

| S.No. | Test Scenario | Expected Result | Status |
| :---: | :--- | :--- | :---: |
| 1 | Create a new account | Account created with 16-digit number, 4-digit PIN, initial balance >= 2000 | Passed |
| 2 | Enter invalid account type | Invalid selection rejected | Passed |
| 3 | Update customer details | Selected information updated (with `DD/MM/YYYY` validation) | Passed |
| 4 | Enter incorrect PIN | Authentication denied | Passed |
| 5 | Deposit a valid amount | Account balance increases & transaction logged | Passed |
| 6 | Deposit zero amount | Invalid amount rejected | Passed |
| 7 | Withdraw a valid amount | Account balance decreases & transaction logged | Passed |
| 8 | Withdraw more than available balance | Insufficient balance message displayed | Passed |
| 9 | View account details | All 10 account fields displayed with masked PIN | Passed |
| 10 | View all accounts | All registered customer records displayed | Passed |
| 11 | View transaction history | Previous deposits and withdrawals displayed in table | Passed |
| 12 | Delete an account | Account and associated transaction history removed | Passed |
| 13 | Save account details | Binary file `customersDetails.dat` saved & reloadable | Passed |
| 14 | Exit the application | Data saved automatically and application exits cleanly | Passed |

## License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.
