# Bank Management Application

A console-based Bank Management Application developed using C++ that simulates core banking operations using Object-Oriented Programming (OOP), file handling, and exception handling.

---

## Features

- Open new bank accounts
- Secure 4-digit PIN authentication
- Deposit money
- Withdraw money
- Check account balance
- View mini statement / transaction history
- Persistent data storage using file handling
- Exception handling for invalid operations
- Automatic account number generation

---

## Technologies Used

- C++
- Object-Oriented Programming (OOP)
- File Handling
- Exception Handling
- STL Vector
- Date & Time Functions

---

## Project Structure

BankManagementApplication/
│
├── main.cpp
├── README.md
└── bank_data/
    ├── accounts.idx
    ├── <account_number>_data.txt
    └── <account_number>_history.txt

---

## Functionalities

### Account Creation
- Create Savings or Current account
- Minimum opening balance: Rs.500
- Secure PIN setup

### Banking Operations
- Deposit money
- Withdraw money
- Balance inquiry
- Mini statement generation

### Data Persistence
- Customer account details stored in files
- Transaction history maintained separately

---

## How to Compile and Run

### Compile

```bash
g++ main.cpp -o bank