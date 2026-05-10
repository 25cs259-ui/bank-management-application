#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <limits>
#include <ctime>
#include <stdexcept>

using namespace std;


string currentDateTime() {
    time_t now = time(nullptr);
    char buf[20];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return string(buf);
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void printLine(char c = '-', int len = 55) {
    cout << string(len, c) << "\n";
}

void printHeader(const string& title) {
    printLine('=');
    cout << setw((55 + title.size()) / 2) << title << "\n";
    printLine('=');
}

double getValidAmount(const string& prompt) {
    double amount;
    while (true) {
        cout << prompt;
        cin >> amount;
        if (cin.fail() || amount <= 0) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  [!] Invalid amount. Please enter a positive number.\n";
        } else {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return amount;
        }
    }
}

class Transaction {
public:
    string type;       
    double amount;
    double balanceAfter;
    string dateTime;

    Transaction(const string& t, double amt, double bal)
        : type(t), amount(amt), balanceAfter(bal), dateTime(currentDateTime()) {}

    string serialize() const {
        return type + "|" + to_string(amount) + "|" +
               to_string(balanceAfter) + "|" + dateTime;
    }

    static Transaction deserialize(const string& line) {
        stringstream ss(line);
        string t, amtStr, balStr, dt;
        getline(ss, t,      '|');
        getline(ss, amtStr, '|');
        getline(ss, balStr, '|');
        getline(ss, dt,     '|');
        Transaction tx(t, stod(amtStr), stod(balStr));
        tx.dateTime = dt;
        return tx;
    }

    void print() const {
        cout << "  " << left << setw(14) << type
             << "Rs." << fixed << setprecision(2) << setw(12) << amount
             << "Balance: Rs." << balanceAfter
             << "   [" << dateTime << "]\n";
    }
};

class Account {
private:
    long long          accountNumber;
    string             holderName;
    string             accountType;    
    double             balance;
    string             pin;           
    vector<Transaction> transactions;

    static const string DATA_DIR;

    string dataFile()    const { return DATA_DIR + to_string(accountNumber) + "_data.txt";    }
    string historyFile() const { return DATA_DIR + to_string(accountNumber) + "_history.txt"; }

public:
    Account() : accountNumber(0), balance(0.0) {}

    Account(long long accNo, const string& name,
            const string& type, double initBalance, const string& pin)
        : accountNumber(accNo), holderName(name),
          accountType(type), balance(initBalance), pin(pin) {}

    long long   getAccountNumber() const { return accountNumber; }
    string      getHolderName()    const { return holderName;    }
    string      getAccountType()   const { return accountType;   }
    double      getBalance()       const { return balance;       }

    bool verifyPin(const string& inputPin) const { return pin == inputPin; }


    void deposit(double amount) {
        if (amount <= 0)
            throw invalid_argument("Deposit amount must be positive.");
        balance += amount;
        transactions.emplace_back("Deposit", amount, balance);
        saveHistory();
        save();
        cout << "\n  [✔] Deposit successful!\n"
             << "      New Balance: Rs." << fixed << setprecision(2) << balance << "\n";
    }

    void withdraw(double amount) {
        if (amount <= 0)
            throw invalid_argument("Withdrawal amount must be positive.");
        if (amount > balance)
            throw runtime_error("Insufficient funds.");
        balance -= amount;
        transactions.emplace_back("Withdrawal", amount, balance);
        saveHistory();
        save();
        cout << "\n  [✔] Withdrawal successful!\n"
             << "      New Balance: Rs." << fixed << setprecision(2) << balance << "\n";
    }

    void checkBalance() const {
        printLine();
        cout << "  Account No  : " << accountNumber          << "\n"
             << "  Holder Name : " << holderName             << "\n"
             << "  Type        : " << accountType            << "\n"
             << "  Balance     : Rs." << fixed << setprecision(2) << balance << "\n";
        printLine();
    }

    void printStatement() const {
        printLine('=');
        cout << "  MINI STATEMENT — Account #" << accountNumber << "\n";
        printLine('=');
        if (transactions.empty()) {
            cout << "  No transactions recorded yet.\n";
        } else {
            for (const auto& tx : transactions)
                tx.print();
        }
        printLine();
    }

    void save() const {
        ofstream out(dataFile());
        if (!out) throw runtime_error("Cannot open data file for writing.");
        out << accountNumber << "\n"
            << holderName    << "\n"
            << accountType   << "\n"
            << fixed << setprecision(2) << balance << "\n"
            << pin           << "\n";
    }

    void saveHistory() const {
        ofstream out(historyFile());
        if (!out) throw runtime_error("Cannot open history file for writing.");
        for (const auto& tx : transactions)
            out << tx.serialize() << "\n";
    }

    bool load(long long accNo) {
        accountNumber = accNo;
        ifstream in(dataFile());
        if (!in) return false;
        getline(in, holderName);
        getline(in, accountType);
        in >> balance;
        in.ignore();
        getline(in, pin);

        ifstream hist(historyFile());
        string line;
        while (getline(hist, line))
            if (!line.empty())
                transactions.push_back(Transaction::deserialize(line));
        return true;
    }
};

const string Account::DATA_DIR = "bank_data/";

class Bank {
private:
    static const string INDEX_FILE;

    long long generateAccountNumber() const {
        return 1000000000LL + (long long)time(nullptr) % 1000000000LL;
    }

    bool accountExists(long long accNo) const {
        ifstream idx(INDEX_FILE);
        long long num;
        while (idx >> num)
            if (num == accNo) return true;
        return false;
    }

    void registerAccount(long long accNo) const {
        ofstream idx(INDEX_FILE, ios::app);
        idx << accNo << "\n";
    }

    Account* loadAccount(long long accNo) const {
        if (!accountExists(accNo)) return nullptr;
        Account* acc = new Account();
        if (!acc->load(accNo)) { delete acc; return nullptr; }
        return acc;
    }

    void handleDeposit(Account* acc) {
        double amt = getValidAmount("  Enter deposit amount: Rs.");
        try { acc->deposit(amt); }
        catch (const exception& e) { cout << "  [!] " << e.what() << "\n"; }
    }

    void handleWithdraw(Account* acc) {
        double amt = getValidAmount("  Enter withdrawal amount: Rs.");
        try { acc->withdraw(amt); }
        catch (const exception& e) { cout << "  [!] " << e.what() << "\n"; }
    }

public:
    void createAccount() {
        printHeader("OPEN NEW ACCOUNT");

        string name, type, pin, pinConfirm;

        cout << "  Full Name        : ";
        getline(cin, name);
        if (name.empty()) { cout << "  [!] Name cannot be empty.\n"; return; }

        cout << "  Account Type     : \n"
             << "    [1] Savings\n"
             << "    [2] Current\n"
             << "  Choice           : ";
        int ch; cin >> ch; cin.ignore();
        type = (ch == 2) ? "Current" : "Savings";

        double initDeposit = getValidAmount("  Initial Deposit   : Rs.");
        if (initDeposit < 500) {
            cout << "  [!] Minimum initial deposit is Rs.500.\n"; return;
        }

        cout << "  Set 4-digit PIN  : ";
        cin >> pin; cin.ignore();
        if (pin.size() != 4 || pin.find_first_not_of("0123456789") != string::npos) {
            cout << "  [!] PIN must be exactly 4 digits.\n"; return;
        }
        cout << "  Confirm PIN      : ";
        cin >> pinConfirm; cin.ignore();
        if (pin != pinConfirm) { cout << "  [!] PINs do not match.\n"; return; }

        long long accNo = generateAccountNumber();
        Account newAcc(accNo, name, type, initDeposit, pin);
        newAcc.save();
        newAcc.saveHistory();
        registerAccount(accNo);

        printLine('=');
        cout << "  [✔] Account Created Successfully!\n"
             << "  Account Number : " << accNo      << "\n"
             << "  Holder Name    : " << name       << "\n"
             << "  Account Type   : " << type       << "\n"
             << "  Opening Balance: Rs." << fixed << setprecision(2) << initDeposit << "\n"
             << "  Date & Time    : " << currentDateTime() << "\n";
        printLine('=');
        cout << "  [!] Please save your account number safely.\n\n";
    }

    void accountLogin() {
        printHeader("ACCOUNT LOGIN");

        long long accNo;
        cout << "  Enter Account Number : ";
        cin >> accNo; cin.ignore();

        Account* acc = loadAccount(accNo);
        if (!acc) {
            cout << "  [!] Account not found.\n\n";
            return;
        }

        string pin;
        cout << "  Enter PIN            : ";
        cin >> pin; cin.ignore();
        if (!acc->verifyPin(pin)) {
            cout << "  [!] Incorrect PIN. Access denied.\n\n";
            delete acc; return;
        }

        cout << "\n  Welcome, " << acc->getHolderName() << "!\n\n";

        int choice;
        do {
            printLine('-');
            cout << "  [1] Deposit\n"
                 << "  [2] Withdraw\n"
                 << "  [3] Check Balance\n"
                 << "  [4] Mini Statement\n"
                 << "  [0] Logout\n";
            printLine('-');
            cout << "  Your choice: ";
            cin >> choice; cin.ignore();

            switch (choice) {
                case 1: handleDeposit(acc);     break;
                case 2: handleWithdraw(acc);    break;
                case 3: acc->checkBalance();    break;
                case 4: acc->printStatement();  break;
                case 0: cout << "  Logged out successfully.\n\n"; break;
                default: cout << "  [!] Invalid option.\n";
            }
        } while (choice != 0);

        delete acc;
    }
    void run() {
#ifdef _WIN32
        system("mkdir bank_data 2>nul");
#else
        system("mkdir -p bank_data");
#endif

        int choice;
        do {
            clearScreen();
            printHeader("BANK MANAGEMENT SYSTEM");
            cout << "  [1] Open New Account\n"
                 << "  [2] Login to Account\n"
                 << "  [0] Exit\n";
            printLine();
            cout << "  Your choice: ";
            cin >> choice; cin.ignore();

            switch (choice) {
                case 1: createAccount(); break;
                case 2: accountLogin();  break;
                case 0:
                    printLine('=');
                    cout << "  Thank you for banking with us. Goodbye!\n";
                    printLine('=');
                    break;
                default:
                    cout << "  [!] Invalid choice. Please try again.\n\n";
            }

            if (choice != 0) {
                cout << "\n  Press ENTER to continue...";
                cin.get();
            }
        } while (choice != 0);
    }
};

const string Bank::INDEX_FILE = "bank_data/accounts.idx";

int main() {
    try {
        Bank bank;
        bank.run();
    } catch (const exception& e) {
        cerr << "\n  [FATAL ERROR] " << e.what() << "\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}