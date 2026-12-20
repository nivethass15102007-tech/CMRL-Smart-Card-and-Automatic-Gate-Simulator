
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>
#include <ctime>
#include <vector>

using namespace std;

const int MAX_CARDS = 500;
const int STATION_COUNT = 7;
const double MINIMUM_ENTRY_BALANCE = 50.0;

struct SmartCard
{
    string cardID;
    string passengerName;
    string phone;
    double balance;
    string status;
    string entryStation;
    string replacementCardID;
};

SmartCard cards[MAX_CARDS];
int cardCount = 0;

int nextCardNumber = 1001;
int nextTransactionNumber = 1001;
int nextJourneyNumber = 1001;

string cardFile = "smart_cards.txt";
string transactionFile = "transactions.txt";
string journeyFile = "journeys.txt";

string stations[STATION_COUNT] =
{
    "Wimco Nagar",
    "Thiruvottiyur",
    "Washermenpet",
    "Central",
    "Egmore",
    "Guindy",
    "Airport"
};

// ==================================================
// GENERAL INPUT FUNCTIONS
// ==================================================

string readText(string message)
{
    string value;
    cout << message;
    getline(cin, value);
    return value;
}

bool readInteger(string message, int &value)
{
    string input;

    cout << message;
    getline(cin, input);

    stringstream ss(input);
    char extra;

    if (!(ss >> value) || (ss >> extra))
    {
        cout << "\nInvalid number. Try again.\n";
        return false;
    }

    return true;
}

bool readAmount(string message, double &value)
{
    string input;

    cout << message;
    getline(cin, input);

    stringstream ss(input);
    char extra;

    if (!(ss >> value) || (ss >> extra) || value <= 0)
    {
        cout << "\nEnter a valid amount greater than zero.\n";
        return false;
    }

    return true;
}

string getDateTime()
{
    time_t now = time(0);
    tm *local = localtime(&now);

    char buffer[80];

    strftime(buffer, sizeof(buffer),
             "%d-%m-%Y %H:%M:%S", local);

    return string(buffer);
}

// This split function preserves empty fields at the end
// of a record, such as a card with no active journey.

vector<string> splitLine(string line)
{
    vector<string> fields;
    string field;
    stringstream ss(line);

    while (getline(ss, field, '|'))
    {
        fields.push_back(field);
    }

    if (!line.empty() && line[line.length() - 1] == '|')
        fields.push_back("");

    return fields;
}

// ==================================================
// FILE MANAGEMENT
// ==================================================

bool saveCards()
{
    ofstream file(cardFile.c_str());

    if (!file)
    {
        cout << "\nUnable to save smart card records.\n";
        return false;
    }

    for (int i = 0; i < cardCount; i++)
    {
        file << cards[i].cardID << "|"
             << cards[i].passengerName << "|"
             << cards[i].phone << "|"
             << fixed << setprecision(2)
             << cards[i].balance << "|"
             << cards[i].status << "|"
             << cards[i].entryStation << "|"
             << cards[i].replacementCardID << "\n";
    }

    file.close();
    return true;
}

void loadCards()
{
    ifstream file(cardFile.c_str());

    if (!file)
        return;

    string line;

    while (getline(file, line))
    {
        vector<string> fields = splitLine(line);

        // Old version: 6 fields.
        // New version: 7 fields.

        if (fields.size() != 6 && fields.size() != 7)
            continue;

        if (cardCount >= MAX_CARDS)
            break;

        double balance = 0;
        stringstream balanceStream(fields[3]);

        if (!(balanceStream >> balance))
            continue;

        if (balance < 0)
            continue;

        cards[cardCount].cardID = fields[0];
        cards[cardCount].passengerName = fields[1];
        cards[cardCount].phone = fields[2];
        cards[cardCount].balance = balance;
        cards[cardCount].status = fields[4];
        cards[cardCount].entryStation = fields[5];

        if (fields.size() == 7)
            cards[cardCount].replacementCardID = fields[6];
        else
            cards[cardCount].replacementCardID = "";

        cardCount++;
    }

    file.close();
}

bool appendTransaction(string cardID,
                       string passenger,
                       string type,
                       double amount,
                       string status)
{
    ofstream file(transactionFile.c_str(), ios::app);

    if (!file)
    {
        cout << "\nUnable to save transaction record.\n";
        return false;
    }

    string transactionID =
        "TXN" + to_string(nextTransactionNumber);

    file << transactionID << "|"
         << cardID << "|"
         << passenger << "|"
         << type << "|"
         << fixed << setprecision(2) << amount << "|"
         << getDateTime() << "|"
         << status << "\n";

    file.close();

    if (!file)
        return false;

    nextTransactionNumber++;
    return true;
}

bool appendJourney(string cardID,
                   string entry,
                   string exitStation,
                   double fare)
{
    ofstream file(journeyFile.c_str(), ios::app);

    if (!file)
    {
        cout << "\nUnable to save journey record.\n";
        return false;
    }

    string journeyID =
        "JRN" + to_string(nextJourneyNumber);

    file << journeyID << "|"
         << cardID << "|"
         << entry << "|"
         << exitStation << "|"
         << fixed << setprecision(2) << fare << "|"
         << getDateTime() << "|"
         << "COMPLETED\n";

    file.close();

    if (!file)
        return false;

    nextJourneyNumber++;
    return true;
}

void loadNextNumbers()
{
    string line;

    ifstream transactionInput(transactionFile.c_str());

    while (getline(transactionInput, line))
    {
        vector<string> fields = splitLine(line);

        if (fields.size() >= 1 &&
            fields[0].find("TXN") == 0)
        {
            int number = 0;
            stringstream ss(fields[0].substr(3));
            ss >> number;

            if (number >= nextTransactionNumber)
                nextTransactionNumber = number + 1;
        }
    }

    transactionInput.close();

    ifstream journeyInput(journeyFile.c_str());

    while (getline(journeyInput, line))
    {
        vector<string> fields = splitLine(line);

        if (fields.size() >= 1 &&
            fields[0].find("JRN") == 0)
        {
            int number = 0;
            stringstream ss(fields[0].substr(3));
            ss >> number;

            if (number >= nextJourneyNumber)
                nextJourneyNumber = number + 1;
        }
    }

    journeyInput.close();

    for (int i = 0; i < cardCount; i++)
    {
        if (cards[i].cardID.find("SC") == 0)
        {
            int number = 0;
            stringstream ss(cards[i].cardID.substr(2));
            ss >> number;

            if (number >= nextCardNumber)
                nextCardNumber = number + 1;
        }
    }
}

// ==================================================
// CARD SEARCH AND DISPLAY
// ==================================================

int findCard(string cardID)
{
    for (int i = 0; i < cardCount; i++)
    {
        if (cards[i].cardID == cardID)
            return i;
    }

    return -1;
}

void displayCard(int index)
{
    cout << "\n------------------------------------";
    cout << "\nCard ID          : " << cards[index].cardID;
    cout << "\nPassenger        : " << cards[index].passengerName;
    cout << "\nPhone            : " << cards[index].phone;

    cout << "\nBalance          : Rs. "
         << fixed << setprecision(2)
         << cards[index].balance;

    cout << "\nStatus           : " << cards[index].status;

    if (cards[index].entryStation != "")
        cout << "\nActive Entry     : " << cards[index].entryStation;
    else
        cout << "\nActive Journey   : No";

    if (cards[index].replacementCardID != "")
        cout << "\nReplacement Card : " << cards[index].replacementCardID;

    cout << "\n------------------------------------\n";
}

void viewAllCards()
{
    if (cardCount == 0)
    {
        cout << "\nNo smart cards registered.\n";
        return;
    }

    cout << "\n========== SMART CARD RECORDS ==========\n";

    for (int i = 0; i < cardCount; i++)
        displayCard(i);
}

void searchCard()
{
    string cardID = readText("\nEnter Smart Card ID: ");

    int index = findCard(cardID);

    if (index == -1)
    {
        cout << "\nCard not found.\n";
        return;
    }

    displayCard(index);
}

// ==================================================
// CREATE SMART CARD
// ==================================================

void createCard()
{
    if (cardCount >= MAX_CARDS)
    {
        cout << "\nMaximum card limit reached.\n";
        return;
    }

    string name = readText("\nEnter passenger name: ");
    string phone = readText("Enter phone number: ");

    if (name.empty() || phone.empty() ||
        name.find('|') != string::npos ||
        phone.find('|') != string::npos)
    {
        cout << "\nInvalid passenger details.\n";
        return;
    }

    SmartCard newCard;

    newCard.cardID = "SC" + to_string(nextCardNumber);
    newCard.passengerName = name;
    newCard.phone = phone;
    newCard.balance = 0;
    newCard.status = "ACTIVE";
    newCard.entryStation = "";
    newCard.replacementCardID = "";

    cards[cardCount] = newCard;
    cardCount++;

    if (!saveCards())
    {
        cardCount--;
        return;
    }

    cout << "\nSmart card created successfully!";
    cout << "\nCard ID: " << newCard.cardID;
    cout << "\nInitial Balance: Rs. 0.00\n";

    nextCardNumber++;
}

// ==================================================
// RECHARGE AND BALANCE
// ==================================================

void rechargeCard()
{
    string cardID = readText("\nEnter Smart Card ID: ");
    int index = findCard(cardID);

    if (index == -1)
    {
        cout << "\nCard not found.\n";
        return;
    }

    if (cards[index].status != "ACTIVE")
    {
        cout << "\nOnly active cards can be recharged.\n";
        return;
    }

    double amount;

    if (!readAmount("\nEnter recharge amount: Rs. ", amount))
        return;

    double oldBalance = cards[index].balance;
    cards[index].balance += amount;

    if (!saveCards())
    {
        cards[index].balance = oldBalance;
        return;
    }

    if (!appendTransaction(cardID,
                           cards[index].passengerName,
                           "RECHARGE",
                           amount,
                           "SUCCESS"))
    {
        cout << "\nWARNING: Recharge balance was updated, "
             << "but its transaction record could not be saved.\n";
        return;
    }

    cout << "\nRecharge successful!";
    cout << "\nNew Balance: Rs. "
         << fixed << setprecision(2)
         << cards[index].balance << "\n";
}

void checkBalance()
{
    string cardID = readText("\nEnter Smart Card ID: ");
    int index = findCard(cardID);

    if (index == -1)
    {
        cout << "\nCard not found.\n";
        return;
    }

    cout << "\nCard ID: " << cards[index].cardID;
    cout << "\nPassenger: " << cards[index].passengerName;

    cout << "\nBalance: Rs. "
         << fixed << setprecision(2)
         << cards[index].balance;

    cout << "\nStatus: " << cards[index].status << "\n";
}

// ==================================================
// STATION SELECTION AND FARE
// ==================================================

int selectStation()
{
    cout << "\n========== SELECT STATION ==========\n";

    for (int i = 0; i < STATION_COUNT; i++)
        cout << i + 1 << ". " << stations[i] << "\n";

    int choice;

    if (!readInteger("\nEnter station number: ", choice))
        return -1;

    if (choice < 1 || choice > STATION_COUNT)
    {
        cout << "\nInvalid station selection.\n";
        return -1;
    }

    return choice - 1;
}

double calculateFare(int entryIndex, int exitIndex)
{
    int difference = entryIndex - exitIndex;

    if (difference < 0)
        difference = -difference;

    if (difference <= 2)
        return 10;

    if (difference <= 5)
        return 20;

    return 30;
}

// ==================================================
// ENTRY GATE
// ==================================================

void enterMetro()
{
    string cardID = readText("\nTap Smart Card - Enter Card ID: ");
    int index = findCard(cardID);

    if (index == -1)
    {
        cout << "\nACCESS DENIED: Invalid card.\n";
        return;
    }

    if (cards[index].status != "ACTIVE")
    {
        cout << "\nACCESS DENIED: Card is not active.\n";
        return;
    }

    if (cards[index].entryStation != "")
    {
        cout << "\nACCESS DENIED: An active journey already exists.\n";
        return;
    }

    if (cards[index].balance < MINIMUM_ENTRY_BALANCE)
    {
        cout << "\nACCESS DENIED: Minimum balance of Rs. "
             << MINIMUM_ENTRY_BALANCE << " required.\n";
        return;
    }

    int stationIndex = selectStation();

    if (stationIndex == -1)
        return;

    string oldEntry = cards[index].entryStation;
    cards[index].entryStation = stations[stationIndex];

    if (!saveCards())
    {
        cards[index].entryStation = oldEntry;
        return;
    }

    if (!appendTransaction(cardID,
                           cards[index].passengerName,
                           "ENTRY",
                           0,
                           "SUCCESS"))
    {
        cout << "\nWARNING: Entry was saved, but transaction logging failed.\n";
    }

    cout << "\n========== ACCESS GRANTED ==========\n";
    cout << "Entry Station: " << cards[index].entryStation;
    cout << "\nGate Status: OPEN\n";
}

// ==================================================
// EXIT GATE
// ==================================================

void exitMetro()
{
    string cardID = readText("\nTap Smart Card - Enter Card ID: ");
    int index = findCard(cardID);

    if (index == -1)
    {
        cout << "\nACCESS DENIED: Invalid card.\n";
        return;
    }

    if (cards[index].status != "ACTIVE")
    {
        cout << "\nACCESS DENIED: Card is not active.\n";
        return;
    }

    if (cards[index].entryStation == "")
    {
        cout << "\nACCESS DENIED: No active journey found.\n";
        return;
    }

    cout << "\nEntry Station: " << cards[index].entryStation << "\n";

    int exitIndex = selectStation();

    if (exitIndex == -1)
        return;

    if (cards[index].entryStation == stations[exitIndex])
    {
        cout << "\nExit station cannot be the same as entry station.\n";
        return;
    }

    int entryIndex = -1;

    for (int i = 0; i < STATION_COUNT; i++)
    {
        if (cards[index].entryStation == stations[i])
        {
            entryIndex = i;
            break;
        }
    }

    if (entryIndex == -1)
    {
        cout << "\nInvalid saved entry station.\n";
        return;
    }

    double fare = calculateFare(entryIndex, exitIndex);

    if (cards[index].balance < fare)
    {
        cout << "\nInsufficient balance.\n";
        cout << "Required Fare: Rs. " << fare << "\n";
        return;
    }

    double oldBalance = cards[index].balance;
    string oldEntry = cards[index].entryStation;

    // Save the journey record first.
    if (!appendJourney(cardID, oldEntry, stations[exitIndex], fare))
    {
        cout << "\nJourney could not be recorded. Card unchanged.\n";
        return;
    }

    // Save the fare transaction.
    if (!appendTransaction(cardID,
                           cards[index].passengerName,
                           "EXIT_FARE",
                           fare,
                           "SUCCESS"))
    {
        cout << "\nWARNING: Journey was recorded, but fare transaction "
             << "logging failed. Card unchanged.\n";
        return;
    }

    cards[index].balance -= fare;
    cards[index].entryStation = "";

    if (!saveCards())
    {
        cards[index].balance = oldBalance;
        cards[index].entryStation = oldEntry;

        cout << "\nWARNING: Records were written, but card update failed.\n";
        cout << "Manual reconciliation may be required.\n";
        return;
    }

    cout << "\n========== EXIT SUCCESSFUL ==========\n";
    cout << "Entry Station: " << oldEntry;
    cout << "\nExit Station: " << stations[exitIndex];

    cout << "\nFare Deducted: Rs. "
         << fixed << setprecision(2) << fare;

    cout << "\nRemaining Balance: Rs. "
         << cards[index].balance;

    cout << "\nGate Status: OPEN\n";
}

// ==================================================
// TRANSACTION HISTORY
// ==================================================

void viewTransactionHistory()
{
    ifstream file(transactionFile.c_str());

    if (!file)
    {
        cout << "\nNo transaction history available.\n";
        return;
    }

    string line;
    bool found = false;

    cout << "\n========== TRANSACTION HISTORY ==========\n";

    while (getline(file, line))
    {
        vector<string> fields = splitLine(line);

        if (fields.size() != 7)
            continue;

        found = true;

        cout << "\nTransaction ID : " << fields[0];
        cout << "\nCard ID        : " << fields[1];
        cout << "\nPassenger      : " << fields[2];
        cout << "\nType           : " << fields[3];
        cout << "\nAmount         : Rs. " << fields[4];
        cout << "\nDate and Time  : " << fields[5];
        cout << "\nStatus         : " << fields[6];
        cout << "\n-----------------------------------------\n";
    }

    file.close();

    if (!found)
        cout << "\nNo transactions found.\n";
}

// ==================================================
// COMPLETED JOURNEY HISTORY
// ==================================================

void viewCompletedJourneys()
{
    ifstream file(journeyFile.c_str());

    if (!file)
    {
        cout << "\nNo journey history available.\n";
        return;
    }

    string line;
    bool found = false;

    cout << "\n========== COMPLETED JOURNEYS ==========\n";

    while (getline(file, line))
    {
        vector<string> fields = splitLine(line);

        if (fields.size() != 7)
            continue;

        found = true;

        cout << "\nJourney ID    : " << fields[0];
        cout << "\nCard ID       : " << fields[1];
        cout << "\nEntry Station : " << fields[2];
        cout << "\nExit Station  : " << fields[3];
        cout << "\nFare          : Rs. " << fields[4];
        cout << "\nDate and Time : " << fields[5];
        cout << "\nStatus        : " << fields[6];
        cout << "\n-----------------------------------------\n";
    }

    file.close();

    if (!found)
        cout << "\nNo completed journeys found.\n";
}

// ==================================================
// BLOCK AND REACTIVATE CARD
// ==================================================

void blockCard()
{
    string cardID = readText("\nEnter Smart Card ID to block: ");
    int index = findCard(cardID);

    if (index == -1)
    {
        cout << "\nCard not found.\n";
        return;
    }

    if (cards[index].status != "ACTIVE")
    {
        cout << "\nOnly active cards can be blocked.\n";
        return;
    }

    if (cards[index].entryStation != "")
    {
        cout << "\nCannot block a card with an active journey.\n";
        return;
    }

    cards[index].status = "BLOCKED";

    if (!saveCards())
    {
        cards[index].status = "ACTIVE";
        return;
    }

    cout << "\nSmart card blocked successfully.\n";
}

void reactivateCard()
{
    string cardID = readText("\nEnter Smart Card ID to reactivate: ");
    int index = findCard(cardID);

    if (index == -1)
    {
        cout << "\nCard not found.\n";
        return;
    }

    if (cards[index].status != "BLOCKED")
    {
        cout << "\nOnly blocked cards can be reactivated.\n";
        return;
    }

    cards[index].status = "ACTIVE";

    if (!saveCards())
    {
        cards[index].status = "BLOCKED";
        return;
    }

    cout << "\nSmart card reactivated successfully.\n";
}

// ==================================================
// VERSION 2.8 - LOST / DAMAGED CARD MANAGEMENT
// ==================================================

void reportLostDamagedCard()
{
    cout << "\n========== LOST / DAMAGED CARD ==========\n";

    string cardID = readText("\nEnter old Smart Card ID: ");
    int oldIndex = findCard(cardID);

    if (oldIndex == -1)
    {
        cout << "\nCard not found.\n";
        return;
    }

    if (cards[oldIndex].status != "ACTIVE")
    {
        cout << "\nOnly active cards can be reported here.\n";
        return;
    }

    if (cards[oldIndex].entryStation != "")
    {
        cout << "\nThis card has an active journey.\n";
        cout << "Resolve the journey before replacement.\n";
        return;
    }

    cout << "\n1. Lost Card\n";
    cout << "2. Damaged Card\n";

    int reason;

    if (!readInteger("\nSelect reason: ", reason))
        return;

    if (reason != 1 && reason != 2)
    {
        cout << "\nInvalid selection.\n";
        return;
    }

    if (cardCount >= MAX_CARDS)
    {
        cout << "\nMaximum card limit reached.\n";
        return;
    }

    string oldStatus = cards[oldIndex].status;
    double oldBalance = cards[oldIndex].balance;

    string oldReplacement = cards[oldIndex].replacementCardID;

    string reasonType;

    if (reason == 1)
        reasonType = "CARD_REPORTED_LOST";
    else
        reasonType = "CARD_REPORTED_DAMAGED";

    // Create a new replacement card.
    SmartCard replacement;

    replacement.cardID = "SC" + to_string(nextCardNumber);
    replacement.passengerName = cards[oldIndex].passengerName;
    replacement.phone = cards[oldIndex].phone;
    replacement.balance = oldBalance;
    replacement.status = "ACTIVE";
    replacement.entryStation = "";
    replacement.replacementCardID = "";

    // Mark the old card as replaced and transfer balance.
    cards[oldIndex].status = "REPLACED";
    cards[oldIndex].balance = 0;
    cards[oldIndex].replacementCardID = replacement.cardID;

    cards[cardCount] = replacement;
    cardCount++;

    if (!saveCards())
    {
        cardCount--;
        cards[oldIndex].status = oldStatus;
        cards[oldIndex].balance = oldBalance;
        cards[oldIndex].replacementCardID = oldReplacement;

        cout << "\nReplacement could not be saved.\n";
        return;
    }

    nextCardNumber++;

    // Record the report and balance transfer.
    bool reportSaved = appendTransaction(
        cardID,
        cards[oldIndex].passengerName,
        reasonType,
        0,
        "SUCCESS"
    );

    bool transferOutSaved = appendTransaction(
        cardID,
        cards[oldIndex].passengerName,
        "BALANCE_TRANSFER_OUT",
        oldBalance,
        "SUCCESS"
    );

    bool transferInSaved = appendTransaction(
        replacement.cardID,
        replacement.passengerName,
        "BALANCE_TRANSFER_IN",
        oldBalance,
        "SUCCESS"
    );

    cout << "\n========== REPLACEMENT COMPLETED ==========\n";

    cout << "Old Card ID        : " << cardID;
    cout << "\nOld Card Status    : REPLACED";

    cout << "\nNew Card ID        : " << replacement.cardID;
    cout << "\nNew Card Status    : ACTIVE";

    cout << "\nTransferred Balance: Rs. "
         << fixed << setprecision(2) << oldBalance;

    cout << "\nOld Card Balance   : Rs. 0.00";

    cout << "\n============================================\n";

    if (!reportSaved || !transferOutSaved || !transferInSaved)
    {
        cout << "\nWARNING: Some transaction log entries could not be saved.\n";
        cout << "Check the transaction file before relying on the report.\n";
    }
    else
    {
        cout << "\nReplacement and transfer records saved successfully.\n";
    }
}

// ==================================================
// ADMIN LOGIN
// ==================================================

bool adminLogin()
{
    string username;
    string password;

    cout << "\n========== ADMIN LOGIN ==========\n";

    cout << "Username: ";
    getline(cin, username);

    cout << "Password: ";
    getline(cin, password);

    if (username == "admin" && password == "admin123")
    {
        cout << "\nAdmin login successful!\n";
        return true;
    }

    cout << "\nInvalid username or password.\n";
    return false;
}

// ==================================================
// ADMIN DASHBOARD
// ==================================================

void adminDashboard()
{
    int active = 0;
    int blocked = 0;
    int lost = 0;
    int damaged = 0;
    int replaced = 0;

    double totalBalance = 0;

    for (int i = 0; i < cardCount; i++)
    {
        if (cards[i].status == "ACTIVE")
            active++;
        else if (cards[i].status == "BLOCKED")
            blocked++;
        else if (cards[i].status == "LOST")
            lost++;
        else if (cards[i].status == "DAMAGED")
            damaged++;
        else if (cards[i].status == "REPLACED")
            replaced++;

        totalBalance += cards[i].balance;
    }

    cout << "\n========== AFC ADMIN DASHBOARD ==========\n";

    cout << "\nTotal Registered Cards : " << cardCount;
    cout << "\nActive Cards           : " << active;
    cout << "\nBlocked Cards          : " << blocked;
    cout << "\nLost Cards             : " << lost;
    cout << "\nDamaged Cards          : " << damaged;
    cout << "\nReplaced Cards         : " << replaced;

    cout << "\nTotal Stored Balance   : Rs. "
         << fixed << setprecision(2) << totalBalance;

    cout << "\n=========================================\n";
}

// ==================================================
// REVENUE REPORT
// ==================================================

void adminReports()
{
    ifstream file(transactionFile.c_str());

    if (!file)
    {
        cout << "\nNo transaction records available.\n";
        return;
    }

    string line;

    double recharge = 0;
    double fare = 0;

    int rechargeCount = 0;
    int fareCount = 0;

    while (getline(file, line))
    {
        vector<string> fields = splitLine(line);

        if (fields.size() != 7 || fields[6] != "SUCCESS")
            continue;

        double amount = 0;
        stringstream ss(fields[4]);

        if (!(ss >> amount))
            continue;

        if (fields[3] == "RECHARGE")
        {
            recharge += amount;
            rechargeCount++;
        }
        else if (fields[3] == "EXIT_FARE")
        {
            fare += amount;
            fareCount++;
        }
    }

    file.close();

    cout << "\n========== AFC REVENUE REPORT ==========\n";

    cout << "\nRecharge Transactions: " << rechargeCount;
    cout << "\nTotal Recharge       : Rs. "
         << fixed << setprecision(2) << recharge;

    cout << "\nFare Transactions    : " << fareCount;
    cout << "\nTotal Fare Collected : Rs. " << fare;

    cout << "\n========================================\n";
}

// ==================================================
// VERSION 2.7 - DAILY AND MONTHLY REPORTS
// ==================================================

bool isValidDate(string date)
{
    if (date.length() != 10 ||
        date[2] != '-' || date[5] != '-')
        return false;

    int day, month, year;
    char dash1, dash2;

    stringstream ss(date);

    if (!(ss >> day >> dash1 >> month >> dash2 >> year))
        return false;

    if (dash1 != '-' || dash2 != '-')
        return false;

    if (year < 2000 || month < 1 || month > 12)
        return false;

    int days[] =
    {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    bool leap =
        (year % 400 == 0) ||
        (year % 4 == 0 && year % 100 != 0);

    if (leap)
        days[1] = 29;

    return day >= 1 && day <= days[month - 1];
}

bool isValidMonth(string value)
{
    if (value.length() != 7 || value[2] != '-')
        return false;

    int month, year;
    char dash;

    stringstream ss(value);

    if (!(ss >> month >> dash >> year))
        return false;

    return dash == '-' &&
           month >= 1 && month <= 12 &&
           year >= 2000;
}

void generateAFCReport(bool monthly)
{
    string selected;

    if (monthly)
    {
        selected = readText("\nEnter month and year (MM-YYYY): ");

        if (!isValidMonth(selected))
        {
            cout << "\nInvalid format. Example: 12-2026\n";
            return;
        }
    }
    else
    {
        selected = readText("\nEnter date (DD-MM-YYYY): ");

        if (!isValidDate(selected))
        {
            cout << "\nInvalid format. Example: 14-12-2026\n";
            return;
        }
    }

    double recharge = 0;
    double fare = 0;

    int rechargeCount = 0;
    int fareCount = 0;
    int journeyCount = 0;

    string line;

    ifstream transactionInput(transactionFile.c_str());

    while (getline(transactionInput, line))
    {
        vector<string> fields = splitLine(line);

        if (fields.size() != 7 || fields[6] != "SUCCESS")
            continue;

        string recordDate = fields[5].substr(0, 10);

        bool matches = monthly
            ? recordDate.substr(3, 7) == selected
            : recordDate == selected;

        if (!matches)
            continue;

        double amount = 0;
        stringstream ss(fields[4]);

        if (!(ss >> amount))
            continue;

        if (fields[3] == "RECHARGE")
        {
            recharge += amount;
            rechargeCount++;
        }
        else if (fields[3] == "EXIT_FARE")
        {
            fare += amount;
            fareCount++;
        }
    }

    transactionInput.close();

    ifstream journeyInput(journeyFile.c_str());

    while (getline(journeyInput, line))
    {
        vector<string> fields = splitLine(line);

        if (fields.size() != 7 || fields[6] != "COMPLETED")
            continue;

        string recordDate = fields[5].substr(0, 10);

        bool matches = monthly
            ? recordDate.substr(3, 7) == selected
            : recordDate == selected;

        if (matches)
            journeyCount++;
    }

    journeyInput.close();

    cout << "\n========================================\n";

    if (monthly)
        cout << "          MONTHLY AFC REPORT\n";
    else
        cout << "           DAILY AFC REPORT\n";

    cout << "========================================\n";
    cout << "Selected Period: " << selected;

    cout << "\n\nCompleted Journeys : " << journeyCount;

    cout << "\nRecharge Count     : " << rechargeCount;
    cout << "\nRecharge Amount    : Rs. "
         << fixed << setprecision(2) << recharge;

    cout << "\nFare Transactions  : " << fareCount;
    cout << "\nFare Collected     : Rs. " << fare;

    cout << "\n----------------------------------------";
    cout << "\nRecharge + Fare    : Rs. " << recharge + fare;
    cout << "\n========================================\n";
}

void dailyMonthlyReports()
{
    int choice;

    do
    {
        cout << "\n========== AFC REPORT MENU ==========\n";
        cout << "1. Daily AFC Report\n";
        cout << "2. Monthly AFC Report\n";
        cout << "3. Return to Admin Panel\n";

        if (!readInteger("\nEnter choice: ", choice))
            continue;

        switch (choice)
        {
            case 1:
                generateAFCReport(false);
                break;

            case 2:
                generateAFCReport(true);
                break;

            case 3:
                break;

            default:
                cout << "\nInvalid choice.\n";
        }

    } while (choice != 3);
}

// ==================================================
// ADMIN PANEL
// ==================================================

void adminPanel()
{
    if (!adminLogin())
        return;

    int choice;

    do
    {
        cout << "\n========== AFC ADMIN PANEL ==========\n";

        cout << "1. View Dashboard\n";
        cout << "2. Block Smart Card\n";
        cout << "3. Reactivate Smart Card\n";
        cout << "4. View All Smart Cards\n";
        cout << "5. View Revenue Reports\n";
        cout << "6. View Transaction History\n";
        cout << "7. View Completed Journeys\n";
        cout << "8. Daily and Monthly Reports\n";
        cout << "9. Report Lost/Damaged Card and Replace\n";
        cout << "10. Logout\n";

        if (!readInteger("\nEnter your choice: ", choice))
            continue;

        switch (choice)
        {
            case 1:
                adminDashboard();
                break;

            case 2:
                blockCard();
                break;

            case 3:
                reactivateCard();
                break;

            case 4:
                viewAllCards();
                break;

            case 5:
                adminReports();
                break;

            case 6:
                viewTransactionHistory();
                break;

            case 7:
                viewCompletedJourneys();
                break;

            case 8:
                dailyMonthlyReports();
                break;

            case 9:
                reportLostDamagedCard();
                break;

            case 10:
                cout << "\nAdmin logged out successfully.\n";
                break;

            default:
                cout << "\nInvalid choice.\n";
        }

    } while (choice != 10);
}

// ==================================================
// MAIN PROGRAM
// ==================================================

int main()
{
    loadCards();
    loadNextNumbers();

    int choice;

    cout << "\n============================================\n";
    cout << "        METRO SMART CARD SYSTEM\n";
    cout << "        AFC SIMULATION - VERSION 2.8\n";
    cout << "============================================\n";

    do
    {
        cout << "\n=============== MAIN MENU ===============\n";

        cout << "1. Create Smart Card\n";
        cout << "2. View All Smart Cards\n";
        cout << "3. Search Smart Card\n";
        cout << "4. Recharge Smart Card\n";
        cout << "5. Check Card Balance\n";
        cout << "6. View Transaction History\n";
        cout << "7. Enter Metro Station\n";
        cout << "8. Exit Metro Station\n";
        cout << "9. View Completed Journeys\n";
        cout << "10. Admin Panel\n";
        cout << "11. Exit Program\n";

        if (!readInteger("\nEnter your choice: ", choice))
            continue;

        switch (choice)
        {
            case 1:
                createCard();
                break;

            case 2:
                viewAllCards();
                break;

            case 3:
                searchCard();
                break;

            case 4:
                rechargeCard();
                break;

            case 5:
                checkBalance();
                break;

            case 6:
                viewTransactionHistory();
                break;

            case 7:
                enterMetro();
                break;

            case 8:
                exitMetro();
                break;

            case 9:
                viewCompletedJourneys();
                break;

            case 10:
                adminPanel();
                break;

            case 11:
                cout << "\nThank you for using Metro Smart Card System!\n";
                break;

            default:
                cout << "\nInvalid choice. Try again.\n";
        }

    } while (choice != 11);

    return 0;
}
