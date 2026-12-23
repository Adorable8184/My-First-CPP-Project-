#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <queue>
#include <stack>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <limits>
#include <ctime>
#include <cctype>

using namespace std;

// ------------------------------ Data records -------------------------------

struct Customer {
    int id{};
    string name;
    string phone;
    string address;
};

struct Account {
    int number{};
    int customerId{};
    double balance{};
    bool active{true};
};

struct Transaction {
    int id{};
    int fromAccount{}; // 0 means not applicable
    int toAccount{};   // 0 means not applicable
    string type;
    double amount{};
    string timestamp;
    string note;
};

// ------------------------------ Input helpers ------------------------------

string trim(const string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

string readLine(const string& prompt) {
    cout << prompt;
    string value;
    getline(cin, value);
    return trim(value);
}

int readInt(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        stringstream ss(s);
        int value;
        char extra;
        if (ss >> value && !(ss >> extra)) return value;
        cout << "Invalid integer. Please try again.\n";
    }
}

double readAmount(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        stringstream ss(s);
        double value;
        char extra;
        if ((ss >> value) && !(ss >> extra) && value >= 0.0) return value;
        cout << "Enter a valid non-negative amount.\n";
    }
}

string currentTimestamp() {
    time_t now = time(nullptr);
    tm* local = localtime(&now);
    if (!local) return "Unknown time";
    stringstream ss;
    ss << put_time(local, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

string cleanField(string s) {
    // Keep the simple text-file format safe from delimiter/newline problems.
    for (char& ch : s) {
        if (ch == '|') ch = '/';
        if (ch == '\n' || ch == '\r') ch = ' ';
    }
    return s;
}

void printMoney(double amount) {
    cout << fixed << setprecision(2) << amount;
}

// --------------------------- 1. Customer linked list ------------------------

class CustomerList {
private:
    struct Node {
        Customer data;
        Node* next;
        explicit Node(const Customer& c) : data(c), next(nullptr) {}
    };
    Node* head = nullptr;

public:
    CustomerList() = default;
    CustomerList(const CustomerList&) = delete;
    CustomerList& operator=(const CustomerList&) = delete;

    ~CustomerList() { clear(); }

    void clear() {
        while (head) {
            Node* old = head;
            head = head->next;
            delete old;
        }
    }

    bool insert(const Customer& c) {
        if (find(c.id)) return false;
        Node* n = new Node(c);
        n->next = head;
        head = n;
        return true;
    }

    Customer* find(int id) {
        Node* cur = head;
        while (cur) {
            if (cur->data.id == id) return &cur->data;
            cur = cur->next;
        }
        return nullptr;
    }

    const Customer* find(int id) const {
        Node* cur = head;
        while (cur) {
            if (cur->data.id == id) return &cur->data;
            cur = cur->next;
        }
        return nullptr;
    }

    bool remove(int id) {
        Node* cur = head;
        Node* prev = nullptr;
        while (cur) {
            if (cur->data.id == id) {
                if (prev) prev->next = cur->next;
                else head = cur->next;
                delete cur;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    vector<Customer> toVector() const {
        vector<Customer> result;
        Node* cur = head;
        while (cur) {
            result.push_back(cur->data);
            cur = cur->next;
        }
        return result;
    }

    void display() const {
        if (!head) {
            cout << "No customers registered.\n";
            return;
        }
        cout << left << setw(10) << "ID" << setw(25) << "Name"
             << setw(18) << "Phone" << "Address\n";
        cout << string(75, '-') << '\n';
        Node* cur = head;
        while (cur) {
            cout << left << setw(10) << cur->data.id
                 << setw(25) << cur->data.name.substr(0, 23)
                 << setw(18) << cur->data.phone
                 << cur->data.address << '\n';
            cur = cur->next;
        }
    }
};

// -------------------------- 2. Binary Search Tree ---------------------------

class CustomerBST {
private:
    struct Node {
        int id;
        Node* left;
        Node* right;
        explicit Node(int value) : id(value), left(nullptr), right(nullptr) {}
    };
    Node* root = nullptr;

    Node* insertNode(Node* node, int id) {
        if (!node) return new Node(id);
        if (id < node->id) node->left = insertNode(node->left, id);
        else if (id > node->id) node->right = insertNode(node->right, id);
        return node;
    }

    bool searchNode(Node* node, int id) const {
        if (!node) return false;
        if (node->id == id) return true;
        return id < node->id ? searchNode(node->left, id)
                             : searchNode(node->right, id);
    }

    Node* minimum(Node* node) {
        while (node && node->left) node = node->left;
        return node;
    }

    Node* deleteNode(Node* node, int id) {
        if (!node) return nullptr;
        if (id < node->id) node->left = deleteNode(node->left, id);
        else if (id > node->id) node->right = deleteNode(node->right, id);
        else {
            if (!node->left) {
                Node* right = node->right;
                delete node;
                return right;
            }
            if (!node->right) {
                Node* left = node->left;
                delete node;
                return left;
            }
            Node* successor = minimum(node->right);
            node->id = successor->id;
            node->right = deleteNode(node->right, successor->id);
        }
        return node;
    }

    void inorderNode(Node* node) const {
        if (!node) return;
        inorderNode(node->left);
        cout << node->id << ' ';
        inorderNode(node->right);
    }

    void destroy(Node* node) {
        if (!node) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    ~CustomerBST() { destroy(root); }

    void insert(int id) { root = insertNode(root, id); }
    bool search(int id) const { return searchNode(root, id); }
    void remove(int id) { root = deleteNode(root, id); }

    void displaySorted() const {
        if (!root) {
            cout << "BST is empty.\n";
            return;
        }
        cout << "Customer IDs in ascending order (inorder): ";
        inorderNode(root);
        cout << '\n';
    }
};

// ------------------------- 3. Account hash table ----------------------------
// Separate chaining: each bucket is a vector of accounts.

class AccountHashTable {
private:
    static const size_t BUCKET_COUNT = 101;
    vector<Account> buckets[BUCKET_COUNT];
    size_t hashFunction(int accountNumber) const {
        return static_cast<size_t>(accountNumber) % BUCKET_COUNT;
    }

public:
    bool insert(const Account& account) {
        size_t index = hashFunction(account.number);
        for (const auto& a : buckets[index])
            if (a.number == account.number) return false;
        buckets[index].push_back(account);
        return true;
    }

    Account* find(int number) {
        size_t index = hashFunction(number);
        for (auto& a : buckets[index])
            if (a.number == number) return &a;
        return nullptr;
    }

    const Account* find(int number) const {
        size_t index = hashFunction(number);
        for (const auto& a : buckets[index])
            if (a.number == number) return &a;
        return nullptr;
    }

    bool remove(int number) {
        size_t index = hashFunction(number);
        auto& bucket = buckets[index];
        for (auto it = bucket.begin(); it != bucket.end(); ++it) {
            if (it->number == number) {
                bucket.erase(it);
                return true;
            }
        }
        return false;
    }

    vector<Account> toVector() const {
        vector<Account> result;
        for (const auto& bucket : buckets)
            for (const auto& a : bucket) result.push_back(a);
        return result;
    }

    size_t size() const {
        size_t total = 0;
        for (const auto& bucket : buckets) total += bucket.size();
        return total;
    }
};

// ------------------------- 4. Transfer graph -------------------------------
// Directed weighted graph: account -> (destination account, amount).

class TransferGraph {
private:
    vector<pair<int, pair<int, double>>> edges;

public:
    void addTransfer(int from, int to, double amount) {
        edges.push_back({from, {to, amount}});
    }

    void displayForAccount(int accountNumber) const {
        bool found = false;
        cout << "Outgoing transfer records for account "
             << accountNumber << ":\n";
        for (const auto& edge : edges) {
            if (edge.first == accountNumber) {
                cout << "  -> Account " << edge.second.first
                     << " | Amount: ";
                printMoney(edge.second.second);
                cout << '\n';
                found = true;
            }
        }
        if (!found) cout << "  No outgoing transfers recorded.\n";
    }

    void displayAll() const {
        if (edges.empty()) {
            cout << "No transfer edges in the graph.\n";
            return;
        }
        cout << "Transfer graph (directed edges):\n";
        for (const auto& edge : edges) {
            cout << edge.first << " -> " << edge.second.first
                 << " (";
            printMoney(edge.second.second);
            cout << ")\n";
        }
    }

    const auto& getEdges() const { return edges; }
};

// -------------------------- 5. Bank system ---------------------------------

class BankSystem {
private:
    CustomerList customers;                 // linked list
    CustomerBST customerIndex;              // BST index
    AccountHashTable accounts;              // hash table
    queue<int> serviceQueue;                // FIFO service queue
    priority_queue<pair<int, int>> priorityRequests; // max heap
    stack<string> activityStack;             // activity stack
    TransferGraph transferGraph;             // graph

    // Array: totals of deposits for 12 months (illustrative statistics).
    double monthlyDeposits[12]{};

    vector<Transaction> transactions;
    int nextTransactionId = 1;

    const string CUSTOMER_FILE = "customers.txt";
    const string ACCOUNT_FILE = "accounts.txt";
    const string TRANSACTION_FILE = "transactions.txt";

    void logActivity(const string& message) {
        activityStack.push(currentTimestamp() + " | " + message);
    }

    void addTransaction(int from, int to, const string& type,
                        double amount, const string& note) {
        Transaction t;
        t.id = nextTransactionId++;
        t.fromAccount = from;
        t.toAccount = to;
        t.type = type;
        t.amount = amount;
        t.timestamp = currentTimestamp();
        t.note = note;
        transactions.push_back(t);
    }

    bool customerHasAccount(int customerId) const {
        for (const Account& a : accounts.toVector())
            if (a.customerId == customerId) return true;
        return false;
    }

    void printAccount(const Account& a) const {
        cout << "Account number : " << a.number << '\n'
             << "Customer ID    : " << a.customerId << '\n'
             << "Balance        : ";
        printMoney(a.balance);
        cout << "\nStatus         : " << (a.active ? "Active" : "Inactive") << '\n';
    }

public:
    // ------------------------- Customer operations -------------------------

    void registerCustomer() {
        Customer c;
        c.id = readInt("Enter unique customer ID: ");
        if (customers.find(c.id)) {
            cout << "That customer ID already exists.\n";
            return;
        }
        c.name = readLine("Enter full name: ");
        c.phone = readLine("Enter phone number: ");
        c.address = readLine("Enter address: ");

        if (c.name.empty()) {
            cout << "Name cannot be empty.\n";
            return;
        }

        if (customers.insert(c)) {
            customerIndex.insert(c.id);
            logActivity("Registered customer " + to_string(c.id));
            cout << "Customer registered successfully.\n";
        }
    }

    void displayCustomers() const { customers.display(); }

    void searchCustomer() const {
        int id = readInt("Enter customer ID: ");
        const Customer* c = customers.find(id); // linked-list linear search
        if (!c) {
            cout << "Customer not found.\n";
            return;
        }
        cout << "Customer found:\n"
             << "ID      : " << c->id << '\n'
             << "Name    : " << c->name << '\n'
             << "Phone   : " << c->phone << '\n'
             << "Address : " << c->address << '\n';
        cout << "BST index check: "
             << (customerIndex.search(id) ? "present" : "not present") << '\n';
    }

    void updateCustomer() {
        int id = readInt("Enter customer ID to update: ");
        Customer* c = customers.find(id);
        if (!c) {
            cout << "Customer not found.\n";
            return;
        }
        string name = readLine("New name (Enter to keep current): ");
        string phone = readLine("New phone (Enter to keep current): ");
        string address = readLine("New address (Enter to keep current): ");
        if (!name.empty()) c->name = name;
        if (!phone.empty()) c->phone = phone;
        if (!address.empty()) c->address = address;
        logActivity("Updated customer " + to_string(id));
        cout << "Customer information updated.\n";
    }

    void deleteCustomer() {
        int id = readInt("Enter customer ID to delete: ");
        if (!customers.find(id)) {
            cout << "Customer not found.\n";
            return;
        }
        if (customerHasAccount(id)) {
            cout << "Cannot delete: customer still has an account. "
                    "Close/remove the account first.\n";
            return;
        }
        customers.remove(id);
        customerIndex.remove(id);
        logActivity("Deleted customer " + to_string(id));
        cout << "Customer deleted.\n";
    }

    void sortCustomers() const {
        vector<Customer> list = customers.toVector();
        if (list.empty()) {
            cout << "No customers to sort.\n";
            return;
        }

        // Bubble sort by customer ID.
        for (size_t i = 0; i + 1 < list.size(); ++i) {
            for (size_t j = 0; j + 1 < list.size() - i; ++j) {
                if (list[j].id > list[j + 1].id)
                    swap(list[j], list[j + 1]);
            }
        }

        cout << "Customers sorted by ID (Bubble Sort):\n";
        for (const auto& c : list)
            cout << c.id << " | " << c.name << " | " << c.phone << '\n';

        // Binary search on the sorted customer ID vector.
        int target = readInt("Enter an ID to find using Binary Search: ");
        vector<int> ids;
        for (const auto& c : list) ids.push_back(c.id);
        int left = 0, right = static_cast<int>(ids.size()) - 1;
        bool found = false;
        while (left <= right) {
            int mid = left + (right - left) / 2;
            if (ids[mid] == target) {
                cout << "Binary Search: ID found at sorted position "
                     << mid << ".\n";
                found = true;
                break;
            }
            if (ids[mid] < target) left = mid + 1;
            else right = mid - 1;
        }
        if (!found) cout << "Binary Search: ID not found.\n";
    }

    // Advanced sorting: Merge Sort (divide-and-conquer), O(n log n) time.
    static void mergeCustomers(vector<Customer>& data, int left,
                               int middle, int right) {
        vector<Customer> first(data.begin() + left, data.begin() + middle + 1);
        vector<Customer> second(data.begin() + middle + 1, data.begin() + right + 1);
        int i = 0, j = 0, k = left;

        while (i < static_cast<int>(first.size()) &&
               j < static_cast<int>(second.size())) {
            if (first[i].id <= second[j].id) data[k++] = first[i++];
            else data[k++] = second[j++];
        }
        while (i < static_cast<int>(first.size())) data[k++] = first[i++];
        while (j < static_cast<int>(second.size())) data[k++] = second[j++];
    }

    static void mergeSortCustomers(vector<Customer>& data, int left, int right) {
        if (left >= right) return;
        int middle = left + (right - left) / 2;
        mergeSortCustomers(data, left, middle);
        mergeSortCustomers(data, middle + 1, right);
        mergeCustomers(data, left, middle, right);
    }

    void advancedSortCustomers() const {
        vector<Customer> list = customers.toVector();
        if (list.empty()) {
            cout << "No customers to sort.\n";
            return;
        }

        mergeSortCustomers(list, 0, static_cast<int>(list.size()) - 1);
        cout << "Customers sorted by ID using Merge Sort (O(n log n)):\n";
        for (const auto& c : list) {
            cout << c.id << " | " << c.name << " | " << c.phone
                 << " | " << c.address << '\n';
        }
    }

    void displayBST() const { customerIndex.displaySorted(); }

    // --------------------------- Account operations ------------------------

    void createAccount() {
        Account a;
        a.number = readInt("Enter new account number: ");
        if (accounts.find(a.number)) {
            cout << "Account number already exists.\n";
            return;
        }
        a.customerId = readInt("Enter owner customer ID: ");
        if (!customers.find(a.customerId)) {
            cout << "Customer does not exist. Register the customer first.\n";
            return;
        }
        a.balance = readAmount("Enter opening balance: ");
        a.active = true;

        if (accounts.insert(a)) {
            addTransaction(0, a.number, "OPENING", a.balance,
                           "Account opened");
            logActivity("Created account " + to_string(a.number));
            cout << "Account created successfully.\n";
        }
    }

    void searchAccount() const {
        int number = readInt("Enter account number: ");
        const Account* a = accounts.find(number);
        if (!a) cout << "Account not found.\n";
        else printAccount(*a);
    }

    void displayAllAccounts() const {
        vector<Account> all = accounts.toVector();
        if (all.empty()) {
            cout << "No accounts available.\n";
            return;
        }
        for (const auto& a : all) {
            cout << "\n-----------------------------\n";
            printAccount(a);
        }
    }

    void closeAccount() {
        int number = readInt("Enter account number to close: ");
        Account* a = accounts.find(number);
        if (!a) {
            cout << "Account not found.\n";
            return;
        }
        if (a->balance != 0.0) {
            cout << "Account must have zero balance before it can be closed.\n";
            return;
        }
        a->active = false;
        logActivity("Closed account " + to_string(number));
        cout << "Account marked inactive. Record retained for history.\n";
    }

    void deposit() {
        int number = readInt("Enter account number: ");
        Account* a = accounts.find(number);
        if (!a || !a->active) {
            cout << "Account not found or inactive.\n";
            return;
        }
        double amount = readAmount("Enter deposit amount: ");
        if (amount <= 0.0) {
            cout << "Amount must be greater than zero.\n";
            return;
        }
        a->balance += amount;
        addTransaction(number, number, "DEPOSIT", amount, "Cash deposit");
        // Record this deposit in the current calendar month.
        time_t now = time(nullptr);
        tm* local = localtime(&now);
        if (local) monthlyDeposits[local->tm_mon] += amount;
        logActivity("Deposit to account " + to_string(number));
        cout << "Deposit successful. New balance: ";
        printMoney(a->balance);
        cout << '\n';
    }

    void withdraw() {
        int number = readInt("Enter account number: ");
        Account* a = accounts.find(number);
        if (!a || !a->active) {
            cout << "Account not found or inactive.\n";
            return;
        }
        double amount = readAmount("Enter withdrawal amount: ");
        if (amount <= 0.0) {
            cout << "Amount must be greater than zero.\n";
            return;
        }
        if (amount > a->balance) {
            cout << "Insufficient balance. Withdrawal rejected.\n";
            return;
        }
        a->balance -= amount;
        addTransaction(number, 0, "WITHDRAWAL", amount, "Cash withdrawal");
        logActivity("Withdrawal from account " + to_string(number));
        cout << "Withdrawal successful. New balance: ";
        printMoney(a->balance);
        cout << '\n';
    }

    void transfer() {
        int from = readInt("Enter sender account number: ");
        int to = readInt("Enter receiver account number: ");
        if (from == to) {
            cout << "Sender and receiver must be different accounts.\n";
            return;
        }

        Account* sender = accounts.find(from);
        Account* receiver = accounts.find(to);
        if (!sender || !receiver || !sender->active || !receiver->active) {
            cout << "Both accounts must exist and be active.\n";
            return;
        }

        double amount = readAmount("Enter transfer amount: ");
        if (amount <= 0.0) {
            cout << "Amount must be greater than zero.\n";
            return;
        }
        if (amount > sender->balance) {
            cout << "Insufficient balance. Transfer rejected.\n";
            return;
        }

        // Both account records are validated before balances are changed.
        sender->balance -= amount;
        receiver->balance += amount;
        addTransaction(from, to, "TRANSFER", amount,
                       "Transfer between bank accounts");
        transferGraph.addTransfer(from, to, amount);
        logActivity("Transfer from " + to_string(from) +
                    " to " + to_string(to));
        cout << "Transfer completed in the simulation.\n";
        cout << "Sender balance: ";
        printMoney(sender->balance);
        cout << "\nReceiver balance: ";
        printMoney(receiver->balance);
        cout << '\n';
    }

    // -------------------------- Transaction records ------------------------

    void displayTransactions() const {
        if (transactions.empty()) {
            cout << "No transaction records.\n";
            return;
        }
        cout << left << setw(6) << "ID" << setw(13) << "Type"
             << setw(12) << "From" << setw(12) << "To"
             << setw(13) << "Amount" << "Timestamp\n";
        cout << string(75, '-') << '\n';
        for (const auto& t : transactions) {
            cout << left << setw(6) << t.id
                 << setw(13) << t.type
                 << setw(12) << (t.fromAccount ? to_string(t.fromAccount) : "-")
                 << setw(12) << (t.toAccount ? to_string(t.toAccount) : "-");
            cout << setw(13) << fixed << setprecision(2) << t.amount
                 << t.timestamp << '\n';
        }
    }

    void displayActivityStack() const {
        if (activityStack.empty()) {
            cout << "Activity stack is empty.\n";
            return;
        }
        // Copy the stack so displaying it does not destroy its contents.
        stack<string> copy = activityStack;
        cout << "Recent activities (newest first):\n";
        while (!copy.empty()) {
            cout << "- " << copy.top() << '\n';
            copy.pop();
        }
    }

    void displayTransferGraph() const { transferGraph.displayAll(); }

    // ----------------------- Queue and priority heap ------------------------

    void addCustomerToQueue() {
        int id = readInt("Enter customer ID to join service queue: ");
        if (!customers.find(id)) {
            cout << "Customer not found.\n";
            return;
        }
        serviceQueue.push(id);
        logActivity("Customer " + to_string(id) + " joined service queue");
        cout << "Customer added to ordinary service queue.\n";
    }

    void serveNextCustomer() {
        if (serviceQueue.empty()) {
            cout << "Ordinary service queue is empty.\n";
            return;
        }
        cout << "Now serving customer ID: " << serviceQueue.front() << '\n';
        serviceQueue.pop();
    }

    void addPriorityRequest() {
        int id = readInt("Enter customer ID: ");
        if (!customers.find(id)) {
            cout << "Customer not found.\n";
            return;
        }
        int priority = readInt("Enter priority (1=low, 5=urgent): ");
        if (priority < 1 || priority > 5) {
            cout << "Priority must be between 1 and 5.\n";
            return;
        }
        // pair sorts by priority first; customer ID breaks ties.
        priorityRequests.push({priority, id});
        logActivity("Added priority service request for " + to_string(id));
        cout << "Priority request added.\n";
    }

    void servePriorityRequest() {
        if (priorityRequests.empty()) {
            cout << "No priority requests.\n";
            return;
        }
        auto request = priorityRequests.top();
        priorityRequests.pop();
        cout << "Serving customer ID " << request.second
             << " with priority " << request.first << ".\n";
    }

    // ------------------------------ Array -----------------------------------

    void displayMonthlyDeposits() const {
        static const string months[12] = {
            "Jan", "Feb", "Mar", "Apr", "May", "Jun",
            "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
        };
        cout << "Deposit totals recorded during this program run:\n";
        for (int i = 0; i < 12; ++i) {
            cout << setw(4) << months[i] << " : ";
            printMoney(monthlyDeposits[i]);
            cout << '\n';
        }
        cout << "(This demonstration array is reset when the program restarts.)\n";
    }

    // ------------------------------ File I/O --------------------------------

    void saveData() const {
        {
            ofstream out(CUSTOMER_FILE);
            if (!out) {
                cout << "Error saving customer file.\n";
                return;
            }
            for (const auto& c : customers.toVector()) {
                out << c.id << '|'
                    << cleanField(c.name) << '|'
                    << cleanField(c.phone) << '|'
                    << cleanField(c.address) << '\n';
            }
        }
        {
            ofstream out(ACCOUNT_FILE);
            if (!out) {
                cout << "Error saving account file.\n";
                return;
            }
            for (const auto& a : accounts.toVector()) {
                out << a.number << '|' << a.customerId << '|'
                    << setprecision(17) << a.balance << '|'
                    << (a.active ? 1 : 0) << '\n';
            }
        }
        {
            ofstream out(TRANSACTION_FILE);
            if (!out) {
                cout << "Error saving transaction file.\n";
                return;
            }
            for (const auto& t : transactions) {
                out << t.id << '|' << t.fromAccount << '|'
                    << t.toAccount << '|' << cleanField(t.type) << '|'
                    << setprecision(17) << t.amount << '|'
                    << cleanField(t.timestamp) << '|'
                    << cleanField(t.note) << '\n';
            }
        }
        cout << "Data saved to customers.txt, accounts.txt and transactions.txt.\n";
    }

    void loadData() {
        // Load customers first because accounts refer to customer IDs.
        {
            ifstream in(CUSTOMER_FILE);
            string line;
            while (getline(in, line)) {
                stringstream ss(line);
                string idText, name, phone, address;
                if (!getline(ss, idText, '|') ||
                    !getline(ss, name, '|') ||
                    !getline(ss, phone, '|') ||
                    !getline(ss, address)) continue;
                try {
                    Customer c{stoi(idText), name, phone, address};
                    if (customers.insert(c)) customerIndex.insert(c.id);
                } catch (...) {
                    // Ignore malformed record in this learning project.
                }
            }
        }
        {
            ifstream in(ACCOUNT_FILE);
            string line;
            while (getline(in, line)) {
                stringstream ss(line);
                string numberText, customerText, balanceText, activeText;
                if (!getline(ss, numberText, '|') ||
                    !getline(ss, customerText, '|') ||
                    !getline(ss, balanceText, '|') ||
                    !getline(ss, activeText)) continue;
                try {
                    Account a;
                    a.number = stoi(numberText);
                    a.customerId = stoi(customerText);
                    a.balance = stod(balanceText);
                    a.active = (stoi(activeText) == 1);
                    if (customers.find(a.customerId)) accounts.insert(a);
                } catch (...) {
                    // Ignore malformed record.
                }
            }
        }
        {
            ifstream in(TRANSACTION_FILE);
            string line;
            while (getline(in, line)) {
                stringstream ss(line);
                string idText, fromText, toText, type, amountText, stamp, note;
                if (!getline(ss, idText, '|') ||
                    !getline(ss, fromText, '|') ||
                    !getline(ss, toText, '|') ||
                    !getline(ss, type, '|') ||
                    !getline(ss, amountText, '|') ||
                    !getline(ss, stamp, '|') ||
                    !getline(ss, note)) continue;
                try {
                    Transaction t;
                    t.id = stoi(idText);
                    t.fromAccount = stoi(fromText);
                    t.toAccount = stoi(toText);
                    t.type = type;
                    t.amount = stod(amountText);
                    t.timestamp = stamp;
                    t.note = note;
                    transactions.push_back(t);
                    nextTransactionId = max(nextTransactionId, t.id + 1);
                    if (t.type == "TRANSFER")
                        transferGraph.addTransfer(t.fromAccount, t.toAccount, t.amount);
                } catch (...) {
                    // Ignore malformed record.
                }
            }
        }
        cout << "Existing data loaded (if data files were present).\n";
    }

    // ------------------------------- Menu -----------------------------------

    void run() {
        loadData();

        while (true) {
            cout << "\n";
            cout << "====================================================\n";
            cout << "          BANK DATA MANAGEMENT SYSTEM\n";
            cout << "====================================================\n";
            cout << " 1. Register customer\n";
            cout << " 2. Display all customers\n";
            cout << " 3. Search customer (linked list + BST check)\n";
            cout << " 4. Update customer\n";
            cout << " 5. Delete customer (only without accounts)\n";
            cout << " 6. Create account\n";
            cout << " 7. Search account (hash table)\n";
            cout << " 8. Display all accounts\n";
            cout << " 9. Deposit\n";
            cout << "10. Withdraw\n";
            cout << "11. Transfer between accounts (graph)\n";
            cout << "12. Display transaction history\n";
            cout << "13. Bubble Sort customers + Binary Search\n";
            cout << "14. Display customer IDs in BST order\n";
            cout << "24. Advanced sorting: Merge Sort customers\n";
            cout << "15. Join ordinary service queue\n";
            cout << "16. Serve next ordinary customer\n";
            cout << "17. Add priority service request (heap)\n";
            cout << "18. Serve highest-priority request\n";
            cout << "19. Display recent activity stack\n";
            cout << "20. Display transfer graph\n";
            cout << "21. Display monthly deposit array\n";
            cout << "22. Close account (zero balance required)\n";
            cout << "23. Save data\n";
            cout << " 0. Save and exit\n";
            cout << "====================================================\n";

            int choice = readInt("Enter choice: ");
            switch (choice) {
                case 1: registerCustomer(); break;
                case 2: displayCustomers(); break;
                case 3: searchCustomer(); break;
                case 4: updateCustomer(); break;
                case 5: deleteCustomer(); break;
                case 6: createAccount(); break;
                case 7: searchAccount(); break;
                case 8: displayAllAccounts(); break;
                case 9: deposit(); break;
                case 10: withdraw(); break;
                case 11: transfer(); break;
                case 12: displayTransactions(); break;
                case 13: sortCustomers(); break;
                case 14: displayBST(); break;
                case 15: addCustomerToQueue(); break;
                case 16: serveNextCustomer(); break;
                case 17: addPriorityRequest(); break;
                case 18: servePriorityRequest(); break;
                case 19: displayActivityStack(); break;
                case 20: displayTransferGraph(); break;
                case 21: displayMonthlyDeposits(); break;
                case 22: closeAccount(); break;
                case 23: saveData(); break;
                case 24: advancedSortCustomers(); break;
                case 0:
                    saveData();
                    cout << "Thank you for using the Bank Data Management System.\n";
                    return;
                default:
                    cout << "Invalid choice. Select a menu option.\n";
            }
        }
    }
};

// --------------------------------- main -------------------------------------

int main() {
    BankSystem bank;
    bank.run();
    return 0;
}
