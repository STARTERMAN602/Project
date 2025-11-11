#include <iostream>
#include <string>
#include <vector>
#include <limits>
#include <ctime>
#include <iomanip>
#include<fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#ifdef USE_MARIADB
#include "MariaDB_Connection.h"
#endif
#ifdef USE_MYSQL
#include "Database/MySQL_Connection.h"
#endif

using namespace std;
string getCurrentDate() {
    time_t now = time(nullptr);
    tm* local = localtime(&now);
    stringstream ss;
    ss << put_time(local, "%Y-%m-%d");
    return ss.str();
}
struct User {
    string name;
    string role;
    string contact;
    string password;
};

vector<User> list_of_User;

// ========================= Utility function =========================
static inline void ltrim(string &s) {
    s.erase(s.begin(), ranges::find_if(s.begin(), s.end(), [](unsigned char ch) {
        return !isspace(ch);
    }));
}
static inline void rtrim(string &s) {
    s.erase(find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
        return !isspace(ch);
    }).base(), s.end());
}
static inline void trim(string &s) { ltrim(s); rtrim(s); }

static inline string toLower(const string &s) {
    string out = s;
    ranges::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return tolower(c);
    });
    return out;
}

bool isValidRole(const string& role) {
    return (role == "admin" || role == "frontliner" || role == "expedition" || role == "courier" ||  role == "guest");
}

// ========================= Users file persistence =========================
void saveUsersToFile() {
    ofstream file("users.txt");
    for (const auto& u : list_of_User) {
        file << u.name << "," << u.role << "," << u.contact << "," << u.password << "\n";
    }
}

void loadUsersFromFile() {
    ifstream file("users.txt");
    if (!file) return;

    string line;
    while (getline(file, line)) {
    User u;
    size_t pos1 = line.find(',');
    size_t pos2 = line.find(',', pos1 + 1);
    size_t pos3 = line.find(',', pos2 + 1);
    if (pos1 == string::npos || pos2 == string::npos || pos3 == string::npos) continue;
    u.name = line.substr(0, pos1);
    u.role = line.substr(pos1 + 1, pos2 - pos1 - 1);
    u.contact = line.substr(pos2 + 1, pos3 - pos2 - 1);
    u.password =line.substr(pos3 + 1);
    list_of_User.push_back(u);
    }
    cout << "Users loaded successfully(" << list_of_User.size() << " total).\n";
}

// ========================= User management =========================
bool isUserExist(const string& name) {
    return std::ranges::any_of(list_of_User, [&](const User& u) {
        return u.name == name;
    });
}

void addUser(const string& name, const string& role, const string& contact, const string& password) {
    if (isUserExist(name)) {
        cout << "User " << name << " already exists." << endl;
        return;
    }
    User u {name, role, contact, password};
    list_of_User.push_back(u);
    cout << "\nUser added successfully:\n";
    cout << "  Name    : " << name << "\n";
    cout << "  Role    : " << role << "\n";
    cout << "  Contact : " << contact << "\n";
    cout << "  Password: " << password << "\n\n";
}

void displayAllUsers() {
    cout << "\n=== Users List ===\n";
    if (list_of_User.empty()) {
        cout << "User unavailable.\n";
    } else {
        for (size_t i = 0; i < list_of_User.size(); ++i) {
            cout << i + 1 << ". " << list_of_User[i].name
                 << " | Role    : " << list_of_User[i].role
                 << " | Contact : " << list_of_User[i].contact
                 << " | Password: " << list_of_User[i].password << "\n";
        }
    }
    cout << "===================\n\n";
}

void deleteUser() {
    displayAllUsers();

    if (list_of_User.empty()) {
        cout << "No users found.\n";
        return;
    }
    cout << "\n=== DELETE USER ===\n";
    cout << "1. Delete Specific User\n";
    cout << "2. Delete All Users\n";
    cout << "Choose one option: ";
    int option1;
    cin >> option1;
    cin.ignore();
    if (option1 == 1) {
        cout << "Delete base on: \n"
             << "1. Name\n"
             << "2. Sequence number\n";
        cout << "Choose one of the following options:\n";
        int option2;
        if (!(cin >> option2)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid option.\n";
            return;
        }
        cin.ignore();

        if (option2 == 1) {
            cout << "Enter username: ";
            string target;
            getline(cin,target);
            trim(target);
            string targetLower = toLower(target);
            auto result = ranges::find_if(list_of_User.begin(), list_of_User.end(),
                    [&](const User& u) {
                    return toLower(u.name) == targetLower;
                });

            if (result == list_of_User.end()) {
                cout << "\nUser '" << target << "' not found.\n";
                return;
            }

            if (toLower(result->role) == "admin") {
                cout << "Admin can't be deleted.\n";
                return;
            }

            cout << "Are you sure you want to delete'" << result->name << "' (y/n)? ";
            char answer;
            cin >> answer;
            cin.ignore();
            if (answer == 'y' || answer == 'Y') {
                list_of_User.erase(result);
                cout << "\nUser deleted successfully.\n";
            } else {
                cout << "Delete cancelled\n";
            }
        }
        else if (option2 == 2) {
            cout << "Enter sequence number: ";
            int sequence = 0;
            if (!(cin >> sequence)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid sequence number.\n";
                return;
            }
            cin.ignore();

            if (sequence < 1 || sequence > static_cast<int>(list_of_User.size())) {
                cout << "Invalid sequence number.\n";
                return;
            }

            size_t idx = static_cast<size_t>(sequence) - 1;
            if (toLower(list_of_User[idx].role) == "admin") {
                cout << "Admin can't be deleted.\n";
                return;
            }

            cout << "Are you sure you want to delete'" << list_of_User[idx].name << "' (y/n)? ";
            char answer;
            cin >> answer;
            cin.ignore();
            if (answer == 'y' || answer == 'Y') {
                list_of_User.erase(list_of_User.begin() + static_cast<long long>(idx));
                cout << "User deleted successfully.\n";
            } else {
                cout << "Delete cancelled\n";
            }
        }
        else {
            cout << "Invalid option.\n";
        }
    } else if (option1 == 2) {
        char confirm;
        cout << "Are you sure want to delete ALL users (except Admin)? (y/n): ";
        cin >> confirm;
        if (confirm == 'y' || confirm == 'Y') {
            vector<User> User;
            for (const auto& user: list_of_User) {
                if (user.role == "admin") {
                    User.push_back(user);
                }
            }
            list_of_User = User;
            ofstream file("users.txt", ios::trunc);
            file.close();
            list_of_User.clear();
            cout << "\nAll users non-admin deleted successfully.\n";
        } else {
            cout << "\nCancelled.\n";
        }
    } else {
        cout << "\nInvalid Option.\n";
    }
}

User* loginUser(const string& username, const string& password) {
    string uname = toLower(username);
    for (auto& u : list_of_User) {
        if (toLower(u.name) == uname && toLower(u.password) == toLower(password)) {
            return &u;
        }
    }
    return nullptr;
}

// ===================================================================
struct payment {
    string paymentType;
    bool isPaid;
    payment() : paymentType("Unknown"), isPaid(false) {}
};
struct Item {
    string tracking_number;
    string name;
    string type;
    string sender;
    string receiver;
    string phone;
    string address;
    string pos_code;
    string weight;
    string amount;
    string status;
    string assignedCourier;
    string assignedExpedition;
    payment payment;
    string createDate;
};

vector<Item> list_of_Items;
// ========================= Items file persistence =========================
void saveItemsToFile() {
    ofstream file("items.txt");
    if (!file.is_open()) {
    cout << "\nUnable to open file.\n";
    return;
    }

    for (const auto& item : list_of_Items) {
        file << item.tracking_number << "|"
             << item.name << "|"
             << item.type << "|"
             << item.sender << "|"
             << item.receiver << "|"
             << item.phone << "|"
             << item.address << "|"
             << item.pos_code << "|"
             << item.weight << "|"
             << item.amount << "|"
             << item.status << "|"
             << item.assignedCourier << "|"
             << item.assignedExpedition << "|"
             << item.payment.paymentType << "|"
             << (item.payment.isPaid ? "1" : "0") << "|"
             << item.createDate << "\n";
    }
        file.close();
}

void loadItemsFromFile() {
    ifstream file("items.txt");
    if (!file.is_open()) {
        cout << "Warning: items.txt not found.\n";
        return;

    }

    list_of_Items.clear();
    string line;

    while (getline(file, line)) {
        if (line.empty()) continue;

        stringstream ss(line);
        Item item;
        string isPaidStr;
        getline(ss, item.tracking_number, '|');
        getline(ss, item.name, '|');
        getline(ss, item.type, '|');
        getline(ss, item.sender, '|');
        getline(ss, item.receiver, '|');
        getline(ss, item.phone, '|');
        getline(ss, item.address, '|');
        getline(ss, item.pos_code, '|');
        getline(ss, item.weight, '|');
        getline(ss, item.amount, '|');
        getline(ss, item.status, '|');
        getline(ss, item.assignedCourier, '|');
        getline(ss, item.assignedExpedition, '|');
        getline(ss, item.payment.paymentType, '|');
        getline(ss, isPaidStr, '|');
        getline(ss, item.createDate, '|');
        item.payment.isPaid = (isPaidStr == "1" || isPaidStr == "true");
        list_of_Items.push_back(item);
    }
    file.close();
    cout << "Items loaded successfully(" << list_of_Items.size() << " total).\n";
}
// ========================= Item management =========================
void addItem(const string& tracking_number, const string& name,const string& type,
    const string& sender, const string& receiver, const string& phone,
    const string& address,const string& pos_code, const string& weight,
    const string& amount, const string& status,
    const string& payType = "Unknown", bool isPaid = false) {
    Item item;
    item.tracking_number = tracking_number;
    item.name = name;
    item.type = type;
    item.sender = sender;
    item.receiver = receiver;
    item.phone = phone;
    item.address = address;
    item.pos_code = pos_code;
    item.weight = weight;
    item.amount = amount;
    item.status = status;
    item.payment.paymentType = payType;
    item.payment.isPaid = isPaid;
    item.createDate = getCurrentDate();
    list_of_Items.push_back(item);
    cout << "\nItem Added: " << name << " (" << tracking_number << ")"
         << "\nType      : " << type
         << "\nDate      : " << item.createDate << "\n";
}
void displayAllItems() {
    cout << "\n=== Item List ===\n";
    if (list_of_Items.empty()) {
        cout << "\nNo items available.\n";
    } else {
        for (size_t i = 0; i < list_of_Items.size(); ++i) {
            cout << i + 1 << "." << list_of_Items[i].name
                 << " | Tracking Number    :" << list_of_Items[i].tracking_number
                 << " | Status             :" << list_of_Items[i].status << endl;
        }
    }
    cout << "===================\n\n";
}

void deleteItem() {
    displayAllItems();
    if (list_of_Items.empty()) {
        cout << "\nNo items available.\n";
        return;
    }
    cout << "\n=== DELETE ITEM ===\n";
    cout << "1. Delete Specific Item\n";
    cout << "2. Delete All Items\n";
    cout << "Choose one option: ";
    int option1;
    cin >> option1;
    cin.ignore();
    if (option1 == 1) {
        cout << "Delete base on: \n"
             << "1. Tracking Number\n"
             << "2. Sequence number\n";
        cout << "Choose one of the following options:\n";
        int option2;
        if (!(cin >> option2)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(),'\n');
            cout << "Invalid option.\n";
            return;
        }
        cin.ignore();
        if (option2 == 1) {
            cout << "Enter item tracking number: ";
            string targetTrackingNumber;
            getline(cin, targetTrackingNumber);
            auto it = ranges::find_if(list_of_Items.begin(), list_of_Items.end(),
                [&](const Item& item){return item.tracking_number == targetTrackingNumber; });
            if (it == list_of_Items.end()) {
                cout << "Item with Tracking Number '" << targetTrackingNumber << "'doesn't exist.\n";
                return;
            }
            cout << "Are you sure you want to delete '" << it->name << "' (y/n)?";
            char answer;
            cin >> answer;
            cin.ignore();
            if (answer == 'y' || answer == 'Y') {
                list_of_Items.erase(it);
                cout << targetTrackingNumber << "('" << it->name << "')" << "deleted\n";
            } else {
                cout << "Delete cancelled\n";
            }
        }
        else if (option2 == 2) {
            cout << "Enter sequence number: ";
            int sequence = 0;
            if (!(cin >> sequence)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(),'\n');
                cout << "Invalid sequence number.\n";
                return;
            }
            if (sequence < 1 || sequence > static_cast<int>(list_of_Items.size())) {
                cout << "Invalid sequence number.\n ";
                return;
            }
            size_t idx = static_cast<size_t>(sequence) - 1;
            cout << "Are you sure want to delete '" << list_of_Items[idx].name << "' (y/n)? ";
            char answer;
            cin >> answer;
            cin.ignore();
            if (answer == 'y' || answer =='Y') {
                list_of_Items.erase(list_of_Items.begin() + static_cast<long long>(idx));
                cout << list_of_Items[idx].name << " " << "deleted successfully.\n";
            } else {
                cout << "Delete cancelled\n";
            }
        }
        else {
            cout << "Invalid option.\n";
        }
    } else if (option1 == 2) {
        char confirm;
        cout << "Are you sure want to delete ALL items data? (y/n): ";
        cin >> confirm;
        if (confirm == 'y' || confirm == 'Y') {
            ofstream file("items.txt", ios::trunc);
            file.close();
            list_of_Items.clear();
            cout << "\nAll items deleted successfully.\n";
        } else {
            cout << "\nCancelled.\n";
        }
    } else {
        cout << "\nInvalid Option.\n";
    }
}

void viewItemDetail() {
    if (list_of_Items.empty()) {
        cout << "\nNo available items.\n";
        return;
    }
    string tracking_number;
    cout << "Insert item Tracking Number: ";
    cin >> tracking_number;
    bool found = false;
    for (const auto& item : list_of_Items) {
        if (item.tracking_number == tracking_number) {
            cout << "\n=== Item Details ===\n";
            cout << "Tracking Number: " << item.tracking_number << endl;
            cout << "Name           : " << item.name << endl;
            cout << "Sender         : " << item.sender << endl;
            cout << "Receiver       : " << item.receiver << endl;
            cout << "Phone          : " << item.phone << endl;
            cout << "Address        : " << item.address << endl;
            cout << "Position Code  : " << item.pos_code << endl;
            cout << "Weight         : " << item.weight << endl;
            cout << "Amount         : " << item.amount << endl;
            cout << "Status         : " << item.status << endl;
            cout << "Courier        : " << item.assignedCourier << endl;
            cout << "Payment        : " << item.payment.paymentType
                 << " (" << (item.payment.isPaid ? "Paid" : "Not paid") << ")\n";
            cout << "Register Date: " << item.createDate << endl;
            cout << "====================\n\n";
            found = true;
            break;
        }
    }
    if (!found) {
        cout << "\nItem with Tracking Number '" << tracking_number << "' not found.\n";
    }
}
string chooseCourier() {
    vector<User> courier;
    for (auto& u : list_of_User) {
        if (toLower(u.role) == "courier") {
            courier.push_back(u);
        }
    }

    if (courier.empty()) {
        cout << "\nNo courier available.\n";
        return "";
    }

    cout << "\n=== Courier List ===\n";
    for (size_t i = 0; i < courier.size(); ++i) {
        cout << i + 1 << "." << courier[i].name
             << " | Contact: " << courier[i].contact << "\n";
    }

    cout << "Choose courier (1-" << courier.size() << "): ";
    int choice;
    cin >> choice;
    cin.ignore();

    if (choice < 1 || choice > static_cast<int>(courier.size())) {
    cout << "\nInvalid courier choice.\n";
    return"";
    }

    return courier[choice-1].name;
}
void assignedCourier() {
    string tracking_number, courierName;
    cout << "\n=== Assign Courier ===\n";
    cout << "Insert item Tracking Number: ";
    getline(cin, tracking_number);
    auto it = ranges::find_if(list_of_Items.begin(), list_of_Items.end(), [&](const Item& item) {
        return item.tracking_number == tracking_number;
    });
    if (it == list_of_Items.end()) {
        cout << "Item with Tracking Number '" << tracking_number << "' not found.\n";
        return;
    }
    cout << "Insert courier name: ";
    getline(cin, courierName);
    it->assignedCourier = courierName;
    it->status = "Assigned";
    cout << "Courier '" << courierName << "' assigned to item '"
         << it->name << "' successfully.\n";
}
void showCourierTasks(const string& courierName) {
    bool found = false;

    cout << "\n=== Delivery Tasks for " << courierName << "===\n";

    for (const auto& item : list_of_Items) {
        if (item.assignedCourier == courierName) {
        found = true;
        cout << "Tracking Number: " << item.tracking_number << "\n";
        cout << "Name           : " << item.name << "\n";
        cout << "Sender         : " << item.sender << "\n";
        cout << "Receiver       : " << item.receiver << "\n";
        cout << "Phone          : " << item.phone << "\n";
        cout << "Address        : " << item.address << "\n";
        cout << "Position Code  : " << item.pos_code << "\n";
        cout << "Weight         : " << item.weight << "\n";
        cout << "Amount         : " << item.amount << "\n";
        cout << "Status         : " << item.status << "\n";
        cout << "--------------------------------------\n";
        }
    }
    if (!found) {
        cout << "\nNo active delivery tasks assigned.\n";
    }
}
void updatePaymentStatus(Item& item) {
    if (item.status == "Delivered") {
        item.payment.isPaid = true;
        if (item.payment.paymentType == "COD")
            cout << "COD payment accepted. Item accepted by Receiver.\n";
        else if (item.payment.paymentType == "PayLater")
            cout << "PayLater payment will be automatically process by System.\n";
        else if (item.payment.paymentType == "Prepaid")
            cout << "Already paid before delivery.\n";
    }
    else if (item.status == "Not at Home" ||
             item.status == "Bad Address" ||
             item.status == "Misroute") {
        item.payment.isPaid = true;
        cout << "Delivery failed and will be redelivered in the next day.\n";
    }
    else if (item.status == "Returned to Sender") {
        item.payment.isPaid = false;
        cout << "Transaction aborted. No payment processed.\n";
    }
}
void updateCourierTasks(const string& courierName) {
    cout << "\n=== Update Courier Task ===\n";
    cout << "Items assigned:\n";
    bool found = false;
    for (auto& item : list_of_Items) {
        if (item.assignedCourier == courierName) {
            found = true;
            cout << "Tracking Number: " << item.tracking_number
                 << "Name           : " << item.name
                 << "Current Status : " << item.status << "\n";
        }
    }
    if (!found) {
        cout << "\nNo item assigned.\n";
        return;
    }
    string tracking_number;
    cout << "\nInsert item Tracking Number: ";
    getline(cin, tracking_number);
    auto it = ranges::find_if(list_of_Items.begin(), list_of_Items.end(),
        [&](const Item& item) {
        return item.tracking_number == tracking_number && item.assignedCourier == courierName;
    });
    if (it == list_of_Items.end()) {
        cout << "Item with Tracking Number '" << tracking_number << "' not found.\n";
        return;
    }
    cout << "\nInsert new status: ";
    string status;
    getline(cin, status);
    it->status = status;
    cout << "\nStatus updated to: " << status << "\n";
    updatePaymentStatus(*it);
}

void updateItemStatus() {
    if (list_of_Items.empty()) {
        cout << "\nNo status.\n";
        return;
    }

    string tracking_number;
    cout << "\nInsert item Tracking Number: ";
    cin >> tracking_number;

    bool found = false;
    for (auto& item : list_of_Items) {
        if (item.tracking_number == tracking_number) {
            found = true;

            cout << "\nLatest status: " << item.status << endl;
            cout << "Choose status: \n";
            cout << "1. Order Created\n";
            cout << "2. Picked Up\n";
            cout << "3. Arrived at Sorting Center\n";
            cout << "4. Arrived at Hub\n";
            cout << "5. Arrived at Warehouse\n";
            cout << "6. On Delivery\n";
            cout << "7. Delivered\n";
            cout << "8. Not at Home\n";
            cout << "9. Bad Address\n";
            cout << "10. Misroute\n";
            cout << "11. Returned to Sender\n";
            cout << "Choice : ";
            int choice;
            cin >> choice;

            switch (choice) {
                case 1: item.status = "Order Created"; break;
                case 2: item.status = "Picked Up"; break;
                case 3: item.status = "Arrived at Sorting Center"; break;
                case 4: item.status = "Arrived at Hub"; break;
                case 5: item.status = "Arrived at Warehouse"; break;
                case 6: item.status = "On Delivery"; break;
                case 7: item.status = "Delivered"; break;
                case 8: item.status = "Not at Home";  break;
                case 9: item.status = "Bad Address"; break;
                case 10: item.status = "Misroute"; break;
                case 11: item.status = "Returned to Sender"; break;
                default: cout << "Invalid choice.\n"; return;
            }
            updatePaymentStatus(item);
            cout << "Item status with Tracking Number: " << tracking_number << "is successfully changed to: " << item.status << endl;
            break;
        }
    }

    if (!found) {
        cout << "Item with Tracking Number '" << tracking_number << "' not found.\n";
    }
}
string chooseExpedition() {
    vector<User> expedition;
    for (auto& u : list_of_User) {
        if (toLower(u.role) == "expedition") {
            expedition.push_back(u);
        }
    }
    if (expedition.empty()) {
        cout << "\nNo expedition available.\n";
        return "";
    }
    cout << "\n=== Expedition List ===\n";
    for (size_t i = 0; i < expedition.size(); ++i) {
        cout << i + 1 << "." << expedition[i].name
             << " | Contact: " << expedition[i].contact << "\n";
    }
    cout << "Choose expedition (1-" << expedition.size() << "): ";
    int choice;
    cin >> choice;
    cin.ignore();
    if (choice < 1 || choice > static_cast<int>(expedition.size())) {
        cout << "\nInvalid expedition choice.\n";
        return"";
    }
    return expedition[choice-1].name;
}
void assignedExpedition() {
    string tracking_number, expeditionName;
    cout << "\n=== Assign Expedition ===\n";
    cout << "Insert item tracking number: ";
    getline(cin, tracking_number);
    auto it = ranges::find_if(list_of_Items.begin(), list_of_Items.end(), [&](const Item& item) {
        return item.tracking_number == tracking_number;
    });
    if (it == list_of_Items.end()) {
        cout << "Item with Tracking Number '" << tracking_number << "' not found.\n";
        return;
    }
    cout << "Insert expedition name: ";
    getline(cin, expeditionName);
    it->assignedExpedition = expeditionName;
    it->status = "Assigned";
    cout << "Expedition '" << expeditionName << "' assigned to item '"
         << it->name << "' successfully.\n";
}

// ========================= Exit confirmation =========================
bool confirmExit(const string& username, const string& role) {
    string choice;
    cout << "\nAre sure want to exit, " << username
         << " (" << role << ")? (y/n): ";
    cin >> choice;

    ranges::transform(choice.begin(), choice.end(), choice.begin(), ::tolower);

    if (choice == "y") {
        cout << username << ", is logged out." << "\n";
        return true;
    } else if (choice == "n") {
        cout << "Log Out Cancelled\n";
        return false;
    } else {
        cout << "Invalid choice.\n";
        return confirmExit(username, role);
    }
}
// ========================= Advance Function =========================
struct warehouse {
    string id;
    string name;
    string location;
    string type;
    int capacity = 0;
};
struct route {
    string routeId;
    string tracking_number;
    string origin;
    string destination;
    string courierName;
    string expeditionName;
    string status;
};

vector<warehouse> list_of_warehouses;
vector<route> list_of_routes;
// ========================= Routes file persistence  =========================
void saveRoutesToFile() {
    ofstream file("routes.txt", ios::trunc);
    if (!file.is_open()) {
        cout << "Error: Unable to open routes.txt for saving.\n";
        return;
    }
    for (const auto& route : list_of_routes) {
        file << route.routeId << '|'
             << route.tracking_number << '|'
             << route.origin << '|'
             << route.destination << '|'
             << route.courierName << '|'
             << route.expeditionName << '|'
             << route.status << '\n';
    }
    file.close();
}
void loadRoutesFromFile() {
    ifstream file("routes.txt");
    if (!file.is_open()) {
        cout << "Warning: Unable to open routes.txt for loading.\n";
        return;
    }
    list_of_routes.clear();
    string line;
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        route route;
        getline(ss, route.routeId, '|');
        getline(ss, route.tracking_number, '|');
        getline(ss, route.origin, '|');
        getline(ss, route.destination, '|');
        getline(ss, route.courierName, '|');
        getline(ss, route.expeditionName, '|');
        getline(ss, route.status, '|');
        list_of_routes.push_back(route);
    }
    file.close();
    cout << "Routes loaded successfully(" << list_of_routes.size() << " total).\n";
}
// ========================= Route Management =========================
void addRoute() {
    route route;
    cout << "\n=== ADD ROUTE ===\n";
    char letter = static_cast<char>('A' + (list_of_routes.size() / 9));
    int number = static_cast<int>(list_of_routes.size() % 9) + 1;
    route.routeId = string(1, letter) + to_string(number);
    cout << "Insert Origin: ";
    getline(cin, route.origin);
    cout << "Insert Destination: ";
    getline(cin, route.destination);
    cout << "Insert item Tracking Number: ";
    getline(cin, route.tracking_number);
    auto it = ranges::find_if(list_of_Items.begin(), list_of_Items.end(), [&](const Item& item) {
        return item.tracking_number == route.tracking_number;
    });
    if (it == list_of_Items.end()) {
        cout << "Item not found. Rout creation failed.\n";
        return;
    }
    route.courierName = it->assignedCourier;
    route.expeditionName = it->assignedExpedition;
    route.status = "Order Created";
    list_of_routes.push_back(route);
    cout << "\nRoute created successfully!\n";
    cout << "Generated Route ID: " << route.routeId << "\n";
    cout << "Courier           : " << route.courierName << "\n";
    cout << "Expedition        : " << route.expeditionName << "\n";
}
void viewAllRoutes() {
    cout << "\n=== ROUTE MONITORING ===\n";
    if (list_of_routes.empty()) {
        cout << "No routes found.\n";
        return;
    }
    for (const auto& route : list_of_routes) {
        cout << "----------------------------------------\n";
        cout << "Route ID            : " << route.routeId << "\n";
        cout << "Item Tracking Number: " << route.tracking_number << "\n";
        cout << "Origin Name         : " << route.origin << "\n";
        cout << "Destination Name    : " << route.destination << "\n";
        cout << "Courier Name        : " << route.courierName << "\n";
        cout << "Expedition Name     : " << route.expeditionName << "\n";
        cout << "Status              : " << route.status << "\n";
    }
    cout << "----------------------------------------\n";
}
// ========================= Warehouse file persistence =========================
void saveWarehousesToFile() {
    ofstream file("warehouses.txt");
    for (const auto& w : list_of_warehouses) {
        file << w.id << "|" << w.name << "|" << w.location << "|"
             << w.type << "|" << w.capacity << "\n";
    }
}
void loadWarehousesFromFile() {
    ifstream file("warehouses.txt");
    if (!file.is_open()) return;
    list_of_warehouses.clear();
    string line;
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        warehouse w;
        string capacityStr;
        getline(ss, w.id, '|');
        getline(ss, w.name, '|');
        getline(ss, w.location, '|');
        getline(ss, w.type, '|');
        getline(ss, capacityStr, '|');
        w.capacity = stoi(capacityStr);
        list_of_warehouses.push_back(w);
    }
    cout << "Warehouses loaded successfully(" << list_of_warehouses.size() << " total).\n";
}
// ========================= Warehouse Management =========================
void addWarehouse() {
    string id, name, location, type;
    int capacity;
    cout << "\nInsert Warehouse ID: ";
    getline(cin, id);
    cout << "\nInsert Warehouse Name: ";
    getline(cin, name);
    cout << "\nInsert Warehouse Location: ";
    getline(cin, location);
    cout <<  "\nInsert Warehouse Type: ";
    getline(cin, type);
    cout << "\nInsert Warehouse Capacity: ";
    cin >> capacity;
    cin.ignore();
    warehouse w {id, name, location, type, capacity};
    list_of_warehouses.push_back(w);
    cout << w.id << "('" << w.name << "')" << "added\n";
}
void displayAllWarehouses() {
    cout << "\n=== Warehouse List ===\n";
    if (list_of_warehouses.empty()) {
        cout << "No warehouses found.\n";
    } else {
        for (size_t i = 0; i < list_of_warehouses.size(); ++i) {
            cout << i+1 << "." << list_of_warehouses[i].name
                 << " | ID: " << list_of_warehouses[i].id
                 << " | Location: " << list_of_warehouses[i].location
                 << " | Type: " << list_of_warehouses[i].type
                 << " | Capacity: " << list_of_warehouses[i].capacity << " " << "m^2 |\n";
        }
    }
    cout << "====================\n";
}
void deleteWarehouse() {
    displayAllWarehouses();
    if (list_of_warehouses.empty()) return;
    cout << "\n=== DELETE WAREHOUSE ===\n";
    cout << "1. Delete Specific Warehouse\n";
    cout << "2. Delete All Warehouses\n";
    cout << "Choose one option: ";
    int option1;
    cin >> option1;
    cin.ignore();
    if (option1 == 1) {
        cout << "Delete base on: \n"
             << "1. ID\n"
             << "2. Sequence Number\n";
        cout << "\nChoose one of the following:\n";
        int option2;
        cin >> option2;
        cin.ignore();
        if (option2 == 1) {
            string id;
            cout << "Enter Warehouse ID: ";
            getline(cin, id);
            auto it = ranges::find_if(list_of_warehouses.begin(), list_of_warehouses.end(),
            [&](const warehouse& w){ return w.id == id; });
            if (it == list_of_warehouses.end()) {
                cout << "Warehouse ID not found.\n";
                return;
            }
            cout << "Are you sure delete'" << it->name << "' (y/n)? ";
            char answer; cin >> answer; cin.ignore();
            if (answer == 'y' || answer == 'Y') {
                list_of_warehouses.erase(it);
                cout << id << "('" << it->name << "')" << "deleted\n";
            }
        } else if (option2 == 2) {
            int sequence;
            cout << "Enter sequence number: ";
            cin >> sequence; cin.ignore();
            if (sequence < 1 || sequence > static_cast<int>(list_of_warehouses.size())) {
                cout << "Invalid sequence number.\n";
                return;
            }
            cout << "Are you sure delete '" << list_of_warehouses[sequence-1].name
                 << "' (y/n)? ";
            char answer; cin >> answer; cin.ignore();
            if (answer == 'y' || answer == 'Y') {
                list_of_warehouses.erase(list_of_warehouses.begin() + sequence -1);
                cout << list_of_warehouses[sequence-1].name << " " << "deleted\n";
            }
        } else {
            cout << "Invalid choice.\n";
        }
    } else if (option1 == 2) {
        char confirm;
        cout << "Are you sure want to delete ALL warehouses data? (y/n): ";
        cin >> confirm;
        if (confirm == 'y' || confirm == 'Y') {
            ofstream file("warehouses.txt", ios::trunc);
            file.close();
            list_of_warehouses.clear();
            cout << "\nAll warehouses deleted successfully.\n";
        } else {
            cout << "\nCancelled.\n";
        }
    } else {
        cout << "\nInvalid Option.\n";
    }
}
// ========================= payment Management =========================

void handlePaymentStatus(const Item& item) {
    cout << "\n=== PAYMENT CHECK ===\n";
    cout << "Payment Type: " << item.payment.paymentType << "\n";
    cout << "Item Status : " << item.status << "\n";
    if (item.status == "Delivered" && item.payment.isPaid) {
        cout << "Item accepted by Receiver and Payment Complete.\n";
    } else if (item.status == "Not at Home" ||
               item.status == "Bad Address" ||
               item.status == "Misroute") {
        cout << "Item returned to the nearest warehouse and will be redelivered in the next day\n";
    } else if (item.status == "Returned to Sender") {
        cout << "Transaction aborted. No payment processed.\n";
    } else {
        if (item.payment.paymentType == "COD")
            cout << "Item will be paid in place.\n";
        else if (item.payment.paymentType == "Prepaid")
            cout << "Item already paid before delivery.\n";
        else if (item.payment.paymentType == "PayLater")
            cout << "PayLater payment will be process after item accepted.\n";
        else
            cout << "Payment status Unknown.\n";
    }
}

// ========================= Menus per Role =========================
void adminMenu(const User* loggedInUser, bool &programRunning) {
    bool loggedOutUser = false;
    do {
        cout << "\n=== ADMIN MENU ===\n";
        cout << "1. Admin Profile\n";
        cout << "2. User Management\n";
        cout << "3. Item Monitoring\n";
        cout << "4. Warehouse Management\n";
        cout << "5. Routes Management\n";
        cout << "6. Payment Management\n";
        cout << "7. Data Save\n";
        cout << "Choose menu: ";
        int choice;
        cin >> choice;
        cin.ignore();

        switch (choice) {
            case 1: {
                cout << "\n=== ADMIN PROFILE ===\n";
                cout << "1. View Profile\n";
                cout << "2. Back\n";
                cout << "Choose: ";
                int submenu;
                cin >> submenu;
                switch (submenu) {
                    case 1: {
                        cout << "\nName: " << loggedInUser->name
                            << "\nRole: " << loggedInUser->role
                            << "\nContact: " << loggedInUser->contact << "\n";
                        break;
                    }
                    case 2: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            case 2: {
                cout << "\n=== USER MANAGEMENT ===\n";
                cout << "1. Add User\n";
                cout << "2. Delete User\n";
                cout << "3. See All Users\n";
                cout << "4. Back\n";
                cout << "Choose: ";
                int submenu1;
                cin >> submenu1;
                switch (submenu1) {
                    case 1: {
                        string name, roleInput, contact, passwordLogIn;
                        cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                        cout << "Insert name: ";
                        getline(cin, name);
                        cout << "Insert role : ";
                        getline(cin, roleInput);
                        trim(roleInput);
                        string roleNorm = toLower(roleInput);
                        if (!isValidRole(roleNorm)) {
                            cout << "Invalid role. Please try again.\n\n";
                            break;
                        }
                        cout << "Insert contact: ";
                        getline(cin, contact);
                        cout << "Insert password: ";
                        getline(cin, passwordLogIn);
                        addUser(name, roleNorm, contact, passwordLogIn);
                        break;
                    }
                    case 2: {deleteUser(); break;}
                    case 3: {displayAllUsers(); break;}
                    case 4: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            case 3: {
                cout << "\n=== ITEM MONITORING ===\n";
                cout << "1. See All Items\n";
                cout << "2. Delete Item\n";
                cout << "3. View Item Detail\n";
                cout << "4. Back\n";
                cout << "Choose: ";
                int submenu2;
                cin >> submenu2;
                switch (submenu2) {
                    case 1: {displayAllItems(); break;}
                    case 2: {deleteItem(); break;}
                    case 3: {viewItemDetail(); break;}
                    case 4: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                    }
                    break;
                }
            case 4: {
                cout << "\n=== WAREHOUSE MANAGEMENT ===\n";
                cout << "1. Add Warehouse\n";
                cout << "2. See All Warehouses\n";
                cout << "3. Delete Warehouse\n";
                cout << "4. Back\n";
                cout << "Choose: ";
                int submenu3;
                cin >> submenu3;
                switch (submenu3) {
                    case 1: {addWarehouse(); break;}
                    case 2: {displayAllWarehouses(); break;}
                    case 3: {deleteWarehouse(); break;}
                    case 4: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            case 5: {
                cout << "\n=== ROUTE MANAGEMENT===\n";
                cout << "1. Add Route\n";
                cout << "2. View All Routes\n";
                cout << "3. Back\n";
                cout << "Choose: ";
                int submenu4;
                cin >> submenu4;
                switch (submenu4) {
                    case 1: {addRoute(); break;}
                    case 2: {viewAllRoutes(); break;}
                    case 3: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            case 6: {
                cout << "\n=== PAYMENT MANAGEMENT ===\n";
                cout << "1. Handle Payment\n";
                cout << "2. Back\n";
                cout << "Choose: ";
                int submenu5;
                cin >> submenu5;
                switch (submenu5) {
                    case 1: {
                        loadItemsFromFile();
                        vector<Item> items;
                        if (items.empty()) {
                            cout << "There are no items.\n";
                            break;
                        }
                        displayAllItems();
                        cout << "Insert item Tracking Number: ";
                        string tracking_number;
                        getline(cin, tracking_number);
                        bool found = false;
                        for (auto &item : items) {
                            if (item.tracking_number == tracking_number) {
                                handlePaymentStatus(item);
                                found = true;
                                break;
                            }
                        }
                        if (!found) {
                            cout << "Item with Tracking Number: " << tracking_number << "not found.\n";
                        }
                        break;
                    }
                    case 2: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            case 7: {
                cout << "\n=== DATA SAVE ===\n";
                cout << "1. Log Out\n";
                cout << "2. Exit\n";
                cout << "3. Back\n";
                cout << "Choose: ";
                int submenu6;
                cin >> submenu6;
                switch (submenu6) {
                    case 1: {
                        if (confirmExit(loggedInUser->name, "admin")) {
                            cout << "\nComplete.Data Saved.\n";
                            saveUsersToFile();
                            saveItemsToFile();
                            saveWarehousesToFile();
                            saveRoutesToFile();
                            loggedOutUser = true;
                        }
                        break;
                    }
                    case 2: {
                        cout << "\n Please Wait.\n";
                        programRunning = false;
                        loggedOutUser = true;
                        break;
                    }
                    case 3: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            default: {
                cout << "\nInvalid Choice. Please, Try Again.\n";
            }
        }
    } while (!loggedOutUser && programRunning);;
}

void frontlinerMenu(const User* user, bool &programRunning) {
    bool loggedOutUser = false;
    do {
        cout << "\n=== FRONTLINER MENU ===\n";
        cout << "1. Frontliner Profile\n";
        cout << "2. Item Management\n";
        cout << "3. Shipment Management\n";
        cout << "4. Data Save\n";
        cout << "Choose menu: ";
        int choice;
        cin >> choice;
        cin.ignore();

        switch (choice) {
            case 1: {
                cout << "\n=== FRONTLINER PROFILE ===\n";
                cout << "1. View Profile\n";
                cout << "2. Back\n";
                cout << "Choose: ";
                int submenu;
                cin >> submenu;
                switch (submenu) {
                    case 1: {
                        cout << "\nName: " << user->name
                             << "\nRole: " << user->role
                             << "\nContact: " << user->contact << "\n";
                        break;
                    }
                    case 2: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
               break;
            }
            case 2: {
                cout << "\n=== ITEM MANAGEMENT ===\n";
                cout << "1. Add Item\n";
                cout << "2. See All Items\n";
                cout << "3. View Item Detail\n";
                cout << "4. Back\n";
                cout << "Choose: ";
                int submenu1;
                cin >> submenu1;
                switch (submenu1) {
                    case 1: {
                        string tracking_number, name, type, sender, receiver, phone, address,
                        pos_code, weight, amount, status, payType;
                        cout << "\nInsert Tracking Number: ";
                        getline(cin, tracking_number);
                        cout << "\nInsert Name: ";
                        getline(cin, name);
                        cout << "\nInsert Type: ";
                        getline(cin, type);
                        cout << "\nInsert Sender: ";
                        getline(cin, sender);
                        cout << "\nInsert Receiver: ";
                        getline(cin, receiver);
                        cout << "\nInsert Phone Number: ";
                        getline(cin, phone);
                        cout << "\nInsert Address: ";
                        getline(cin, address);
                        cout << "\nInsert Position Code: ";
                        getline(cin, pos_code);
                        cout << "\nInsert Weight: ";
                        getline(cin, weight);
                        cout << "\nInsert Amount: ";
                        getline(cin, amount);
                        cout << "\nInsert Status: ";
                        getline(cin, status);
                        cout << "\nPayment Type: ";
                        getline(cin, payType);
                        addItem(tracking_number, name, type, sender, receiver, phone, address,
                                pos_code, weight, amount, status, payType);
                        break;
                    }
                    case 2: {displayAllItems(); break;}
                    case 3: {viewItemDetail(); break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            case 3: {
                cout << "\n=== SHIPMENT MANAGEMENT ===\n";
                cout << "1. Assign Courier\n";
                cout << "2. Assign Expedition\n";
                cout << "3. Update Shipment Status\n";
                cout << "4. Back\n";
                cout << "Choose: ";
                int submenu2;
                cin >> submenu2;
                switch (submenu2) {
                    case 1: {assignedCourier(); break;}
                    case 2: {assignedExpedition(); break;}
                    case 3: {updateItemStatus(); break;}
                    case 4: {break;}
                    default: {cout << "Invalid input.\n";}
                }
                break;
            }
            case 4: {
                cout << "\n=== DATA SAVE ===\n";
                cout << "1. Log Out\n";
                cout << "2. Exit\n";
                cout << "3. Back\n";
                cout << "Choose: ";
                int submenu3;
                cin >> submenu3;
                switch (submenu3) {
                    case 1 : {
                        if (confirmExit(user->name, "agent")) {
                            cout << "\nComplete.Data Saved.\n";
                            saveItemsToFile();
                            loggedOutUser = true;
                        }
                        break;
                    }
                    case 2: {
                        cout << "\nPlease Wait.\n";
                        programRunning = false;
                        loggedOutUser = true;
                        break;
                    }
                    case 3: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            default: {
                cout << "\n Invalid choice. Try again.\n";
            }
        }
    } while (!loggedOutUser && programRunning);
}

void courierMenu(const User* user, bool &programRunning) {
    bool loggedOutUser = false;
    do {
        cout << "\n=== COURIER MENU ===\n";
        cout << "1. Courier Profile\n";
        cout << "2. Task Management\n";
        cout << "3. Data Save\n";
        cout << "choose menu: ";
        int choice;
        cin >> choice;
        cin.ignore();

        switch (choice) {
            case 1: {
                cout << "\n=== COURIER PROFILE ===\n";
                cout << "1. View Profile\n";
                cout << "2. Performance\n";
                cout << "3. Back\n";
                cout << "Choose: ";
                int submenu;
                cin >> submenu;
                switch (submenu) {
                    case 1: {
                        cout << "\nName: " << user->name
                             << "\nRole: " << user->role
                             << "\nContact: " << user->contact << "\n";
                        break;
                    }
                    case 3: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            case 2: {
                cout << "\n=== TASK MANAGEMENT ===\n";
                cout << "1. View Task\n";
                cout << "2. Update Task\n";
                cout << "3. Back\n";
                cout << "Choose: ";
                int submenu1;
                cin >> submenu1;
                switch (submenu1) {
                    case 1: {showCourierTasks(user->name); break;}
                    case 2: {updateCourierTasks(user->name); break;}
                    case 3: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            case 3: {
                cout << "\n=== DATA SAVE ===\n";
                cout << "1. Log Out\n";
                cout << "2. Exit\n";
                cout << "3. Back\n";
                cout << "Choose: ";
                int submenu2;
                cin >> submenu2;
                switch (submenu2) {
                    case 1: {
                        if (confirmExit(user->name, "courier")) {
                            cout << "\nComplete.Data Saved.\n";
                            saveItemsToFile();
                            loggedOutUser = true;
                        }
                        break;
                    }
                    case 2: {
                        cout << "\nPlease Wait.\n";
                        programRunning = false;
                        loggedOutUser = true;
                        break;
                    }
                    case 3: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            default: {
                cout << "\n Invalid choice. Try again.\n";
            }
        }
    } while (!loggedOutUser && programRunning);
}

void guestMenu(const User* user, bool &programRunning) {
    bool loggedOutUser = false;
    do {
        cout << "\n=== GUEST MENU ===\n";
        cout << "1. Guest Profile\n";
        cout << "2. Item Tracking\n";
        cout << "3. Rate and Comment\n";
        cout << "4. Data Save\n";
        int choice;
        cin >> choice;
        cin.ignore();

        switch (choice) {
            case 1: {
                cout << "\n=== GUEST PROFILE ===\n";
                cout << "1. View Profile\n";
                cout << "2. Back\n";
                cout << "Choose: ";
                int submenu;
                cin >> submenu;
                switch (submenu) {
                    case 1: {
                        cout << "\nName: " << user->name
                            << "\nRole: " << user->role
                            << "\nContact: " << user->contact << "\n";
                        break;
                    }
                    case 2: {break;}
                    default: {cout << "Invalid choice.\n"; break;}
                }
                break;
            }
            case 2: {

            }
        }
    }while (!loggedOutUser && programRunning);
}
// ========================= Main program =========================
int main () {
#ifdef USE_MARIADB
    db_mariadb::MariaDB_Connection::connect("127.0.0.1", 3306, "root", "", "testdb");
#endif

#ifdef USE_MYSQL
    db_mysql::MySQL_Connection::connect("127.0.0.1", 3307, "root", "Arnoldadra03092006!");
#endif

    loadUsersFromFile();
    loadItemsFromFile();
    loadWarehousesFromFile();
    loadRoutesFromFile();

    bool adminExists = ranges::any_of(list_of_User.begin(), list_of_User.end(), [](const User &u) {
        return toLower(u.name) == "admin";
    });
    if (!adminExists) addUser("admin", "admin", "-", "admin123");

    bool programRunning = true;

    while (programRunning) {
        cout << "\n";
        cout << "============== WELCOME =================" << "\n";
        cout << "Please enter your username and password" << "\n";
        string username, password;
        cout << "User     :";
        cin >> username;
        cout << "Password :";
        cin >> password;

        User* loggedInUser = loginUser(username, password);
        if (!loggedInUser) {
            cout << "\nLogin Failed! Password or Username is Incorrect. Try Again." << "\n";
            continue;
        }

        cout << "\n Login Successful! Welcome, " << loggedInUser->name
             << " (" << loggedInUser->role << ")\n";

        string role = toLower(loggedInUser->role);
        if (role == "admin") adminMenu(loggedInUser, programRunning);
        else if (role == "frontliner") frontlinerMenu(loggedInUser, programRunning);
        else if (role == "courier") courierMenu(loggedInUser, programRunning);
        else if (role == "guest") guestMenu(loggedInUser, programRunning);

        if (!programRunning) break;

    }
    saveUsersToFile();
    saveItemsToFile();
    saveWarehousesToFile();
    saveRoutesToFile();
    cout << "\n All Data Saved. Exit...\n";
    return 0;

}
