#include <iostream>
#include <string>
#include <fstream>
#include <iomanip>
#include <limits>
#include <cmath>
#include <cctype>
using namespace std;

const int MAX_FARMERS = 100;
const int MAX_COLLECTIONS = 1000;

const char FARMER_FILE[] = "DairyFarmers.dat";
const char COLLECTION_FILE[] = "MilkCollections.dat";

// Fixed-size records are used for binary file storage.
// std::string objects are not written directly to binary files.
struct FarmerRecord
{
    int farmerID;
    char name[100];
    char contact[20];
    double totalMilk;
    double totalPayment;
    int totalDeliveries;
};

struct CollectionRecord
{
    int collectionID;
    int farmerID;
    char milkType[12];
    char date[11];
    char shift[10];
    double quantity;
    double fatPercentage;
    double ratePerLitre;
    double totalPayment;
};


// ======================================================
// CLASS 1: DAIRY ACCOUNT
// Stores farmer details and cumulative delivery totals.
// ======================================================

class DairyAccount
{
private:
    int farmerID;
    string name;
    string contact;

    double totalMilk;
    double totalPayment;
    int totalDeliveries;

    static int accountCount;

public:

    // Default constructor
    DairyAccount()
        : farmerID(0), name(""), contact(""),
          totalMilk(0.0), totalPayment(0.0),
          totalDeliveries(0)
    {
    }

    // Parameterized constructor
    DairyAccount(int id, string farmerName, string phone)
        : farmerID(id), name(farmerName), contact(phone),
          totalMilk(0.0), totalPayment(0.0),
          totalDeliveries(0)
    {
    }

    // Copy constructor
    DairyAccount(const DairyAccount &other)
        : farmerID(other.farmerID),
          name(other.name),
          contact(other.contact),
          totalMilk(other.totalMilk),
          totalPayment(other.totalPayment),
          totalDeliveries(other.totalDeliveries)
    {
    }

    // Copy assignment operator
    DairyAccount& operator=(const DairyAccount &other)
    {
        if (this != &other)
        {
            farmerID = other.farmerID;
            name = other.name;
            contact = other.contact;
            totalMilk = other.totalMilk;
            totalPayment = other.totalPayment;
            totalDeliveries = other.totalDeliveries;
        }

        return *this;
    }

    // Destructor
    ~DairyAccount()
    {
        // No manual memory cleanup is required.
        // The string class manages its own memory.
    }

    // Inline getter using this pointer
    inline int getFarmerID() const
    {
        return this->farmerID;
    }

    string getName() const
    {
        return name;
    }

    string getContact() const
    {
        return contact;
    }

    double getTotalMilk() const
    {
        return totalMilk;
    }

    double getTotalPayment() const
    {
        return totalPayment;
    }

    int getTotalDeliveries() const
    {
        return totalDeliveries;
    }

    // Static member functions
    static int getAccountCount()
    {
        return accountCount;
    }

    static void registerAccount()
    {
        accountCount++;
    }

    // Update farmer totals after a successful delivery
    void addDelivery(double quantity, double payment)
    {
        totalMilk += quantity;
        totalPayment += payment;

        totalMilk = round(totalMilk * 100) / 100;
        totalPayment = round(totalPayment * 100) / 100;

        totalDeliveries++;
    }

    // Display farmer details
    void displayDetails() const
    {
        cout << fixed << setprecision(2);

        cout << "\n------------------------------------------";
        cout << "\n             FARMER DETAILS";
        cout << "\n------------------------------------------";
        cout << "\nFarmer ID: " << farmerID;
        cout << "\nName: " << name;
        cout << "\nContact: " << contact;
        cout << "\nTotal Milk Supplied: " << totalMilk << " litres";
        cout << "\nTotal Deliveries: " << totalDeliveries;
        cout << "\nTotal Payment Payable: Rs. " << totalPayment;
        cout << "\n------------------------------------------\n";
    }

    // Friend function and friend class
    friend void displayFarmerSummary(const DairyAccount &account);
    friend class DairyCooperative;
};


// Definition of static data member
int DairyAccount::accountCount = 0;


// ======================================================
// FRIEND FUNCTION
// ======================================================

void displayFarmerSummary(const DairyAccount &account)
{
    cout << fixed << setprecision(2);

    cout << "\n------------- FARMER PAYMENT SUMMARY -------------";
    cout << "\nFarmer ID: " << account.farmerID;
    cout << "\nFarmer Name: " << account.name;
    cout << "\nTotal Milk: " << account.totalMilk << " litres";
    cout << "\nTotal Deliveries: " << account.totalDeliveries;
    cout << "\nTotal Payment Payable: Rs. " << account.totalPayment;
    cout << "\n---------------------------------------------------\n";
}


// ======================================================
// CLASS 2: DAIRY COOPERATIVE
// Manages farmer accounts and milk collection records.
// ======================================================

class DairyCooperative
{
private:

    DairyAccount farmers[MAX_FARMERS];
    CollectionRecord collections[MAX_COLLECTIONS];

    int farmerCount;
    int collectionCount;
    int nextCollectionID;

    // Find a farmer using Farmer ID
    int findFarmerIndex(int id) const
    {
        for (int i = 0; i < farmerCount; i++)
        {
            if (farmers[i].farmerID == id)
                return i;
        }

        return -1;
    }

    // Copy a string safely into a fixed-size character array
    void copyText(char destination[], const string &source, int size) const
    {
        int i = 0;

        while (i < size - 1 &&
               i < static_cast<int>(source.length()))
        {
            destination[i] = source[i];
            i++;
        }

        destination[i] = '\0';
    }

    // Convert a farmer object into a binary file record
    FarmerRecord createFarmerRecord(int index) const
    {
        FarmerRecord record{};

        record.farmerID = farmers[index].farmerID;

        copyText(record.name, farmers[index].name, 100);
        copyText(record.contact, farmers[index].contact, 20);

        record.totalMilk = farmers[index].totalMilk;
        record.totalPayment = farmers[index].totalPayment;
        record.totalDeliveries = farmers[index].totalDeliveries;

        return record;
    }

    // Save or update a farmer record using seekp()
    bool saveFarmerRecord(int index)
    {
        fstream file(FARMER_FILE, ios::in | ios::out | ios::binary);

        // Create the file if it does not exist
        if (!file)
        {
            file.open(FARMER_FILE, ios::out | ios::binary);

            if (!file)
            {
                cout << "\nUnable to create farmer data file!\n";
                return false;
            }

            file.close();
            file.open(FARMER_FILE, ios::in | ios::out | ios::binary);
        }

        if (!file)
        {
            cout << "\nUnable to open farmer data file!\n";
            return false;
        }

        FarmerRecord record = createFarmerRecord(index);

        file.seekp(
            static_cast<streamoff>(index) * sizeof(FarmerRecord),
            ios::beg
        );

        file.write(
            reinterpret_cast<const char*>(&record),
            sizeof(FarmerRecord)
        );

        bool success = file.good();
        file.close();

        return success;
    }

    // Append a milk collection record to the binary file
    bool saveCollectionRecord(const CollectionRecord &record)
    {
        ofstream file(COLLECTION_FILE, ios::binary | ios::app);

        if (!file)
        {
            cout << "\nUnable to open collection data file!\n";
            return false;
        }

        file.write(
            reinterpret_cast<const char*>(&record),
            sizeof(CollectionRecord)
        );

        bool success = file.good();
        file.close();

        return success;
    }

    // Load farmer records when the program starts
    void loadFarmers()
    {
        ifstream file(FARMER_FILE, ios::binary);

        if (!file)
            return;

        FarmerRecord record{};

        while (farmerCount < MAX_FARMERS &&
               file.read(
                   reinterpret_cast<char*>(&record),
                   sizeof(FarmerRecord)
               ))
        {
            record.name[99] = '\0';
            record.contact[19] = '\0';

            farmers[farmerCount] =
                DairyAccount(
                    record.farmerID,
                    string(record.name),
                    string(record.contact)
                );

            farmers[farmerCount].totalMilk = record.totalMilk;
            farmers[farmerCount].totalPayment = record.totalPayment;
            farmers[farmerCount].totalDeliveries = record.totalDeliveries;

            farmerCount++;
            DairyAccount::registerAccount();
        }

        file.close();
    }

    // Load collection records when the program starts
    void loadCollections()
    {
        ifstream file(COLLECTION_FILE, ios::binary);

        if (!file)
            return;

        CollectionRecord record{};

        while (collectionCount < MAX_COLLECTIONS &&
               file.read(
                   reinterpret_cast<char*>(&record),
                   sizeof(CollectionRecord)
               ))
        {
            record.milkType[11] = '\0';
            record.date[10] = '\0';
            record.shift[9] = '\0';

            collections[collectionCount] = record;

            if (record.collectionID >= nextCollectionID)
                nextCollectionID = record.collectionID + 1;

            collectionCount++;
        }

        file.close();
    }

    // Read and validate a positive decimal value
    bool readPositiveAmount(double &amount, const string &message)
    {
        cout << message;

        if (!(cin >> amount))
        {
            cout << "\nInvalid numeric input!\n";

            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            return false;
        }

        if (!isfinite(amount) || amount <= 0)
        {
            cout << "\nValue must be a positive number.\n";
            return false;
        }

        amount = round(amount * 100) / 100;

        return true;
    }

    // Read and validate Farmer ID
    bool readFarmerID(int &id)
    {
        cout << "Enter Farmer ID: ";

        if (!(cin >> id))
        {
            cout << "\nInvalid Farmer ID!\n";

            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            return false;
        }

        if (id <= 0)
        {
            cout << "\nFarmer ID must be positive.\n";
            return false;
        }

        return true;
    }

    // Validate date in YYYY-MM-DD format and basic ranges
    bool validDate(const string &date) const
    {
        if (date.length() != 10 ||
            date[4] != '-' ||
            date[7] != '-')
        {
            return false;
        }

        for (int i = 0; i < 10; i++)
        {
            if (i == 4 || i == 7)
                continue;

            if (!isdigit(static_cast<unsigned char>(date[i])))
                return false;
        }

        int month = stoi(date.substr(5, 2));
        int day = stoi(date.substr(8, 2));

        return month >= 1 && month <= 12 &&
               day >= 1 && day <= 31;
    }

    // Calculate the rate based on milk type and fat percentage
    double calculateRate(const string &type, double fat) const
    {
        if (type == "Cow")
        {
            if (fat < 3.25)
                return 30.0;
            else if (fat < 3.75)
                return 32.0;
            else
                return 35.0;
        }

        if (fat < 6.25)
            return 45.0;
        else if (fat < 6.75)
            return 48.0;
        else
            return 52.0;
    }

    // Display one collection record
    void displayCollectionRecord(const CollectionRecord &record) const
    {
        cout << fixed << setprecision(2);

        cout << left
             << setw(10) << record.collectionID
             << setw(11) << record.farmerID
             << setw(11) << record.milkType
             << setw(11) << record.quantity
             << setw(9) << record.fatPercentage
             << setw(9) << record.ratePerLitre
             << setw(13) << record.totalPayment
             << setw(13) << record.date
             << setw(10) << record.shift
             << '\n';
    }

    // Display collection table headings
    void displayCollectionHeading() const
    {
        cout << left
             << setw(10) << "Coll.ID"
             << setw(11) << "Farmer ID"
             << setw(11) << "Type"
             << setw(11) << "Litres"
             << setw(9) << "Fat%"
             << setw(9) << "Rate"
             << setw(13) << "Payment"
             << setw(13) << "Date"
             << setw(10) << "Shift"
             << '\n';

        cout << string(97, '-') << '\n';
    }

public:

    // DairyCooperative constructor
    DairyCooperative()
        : farmerCount(0),
          collectionCount(0),
          nextCollectionID(1001)
    {
        loadFarmers();
        loadCollections();
    }

    // Register a new farmer
    void addFarmer()
    {
        if (farmerCount >= MAX_FARMERS)
        {
            cout << "\nMaximum farmer limit reached!\n";
            return;
        }

        int id;

        if (!readFarmerID(id))
            return;

        if (findFarmerIndex(id) != -1)
        {
            cout << "\nFarmer ID already exists!\n";
            return;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        string farmerName;
        string contact;

        cout << "Enter Farmer Name: ";
        getline(cin, farmerName);

        if (farmerName.empty() || farmerName.length() > 99)
        {
            cout << "\nName must contain 1 to 99 characters.\n";
            return;
        }

        bool validName = false;

        for (char ch : farmerName)
        {
            if (!isspace(static_cast<unsigned char>(ch)))
            {
                validName = true;
                break;
            }
        }

        if (!validName)
        {
            cout << "\nName cannot contain only spaces.\n";
            return;
        }

        cout << "Enter 10-digit Contact Number: ";
        getline(cin, contact);

        if (contact.length() != 10)
        {
            cout << "\nContact number must contain exactly 10 digits.\n";
            return;
        }

        for (char ch : contact)
        {
            if (!isdigit(static_cast<unsigned char>(ch)))
            {
                cout << "\nContact number must contain digits only.\n";
                return;
            }
        }

        farmers[farmerCount] = DairyAccount(id, farmerName, contact);

        if (saveFarmerRecord(farmerCount))
        {
            farmerCount++;
            DairyAccount::registerAccount();

            cout << "\nFarmer registered successfully!\n";
        }
        else
        {
            cout << "\nFarmer registration failed because the record "
                 << "could not be saved.\n";
        }
    }

    // View an individual farmer account and saved file record
    void viewFarmer()
    {
        int id;

        if (!readFarmerID(id))
            return;

        int index = findFarmerIndex(id);

        if (index == -1)
        {
            cout << "\nFarmer not found!\n";
            return;
        }

        // Pointer to object
        DairyAccount *ptr = &farmers[index];

        ptr->displayDetails();

        // Friend function
        displayFarmerSummary(*ptr);

        // Read the selected farmer record directly using seekg()
        ifstream file(FARMER_FILE, ios::binary);

        if (!file)
        {
            cout << "\nUnable to open farmer data file!\n";
            return;
        }

        FarmerRecord record{};

        file.seekg(
            static_cast<streamoff>(index) * sizeof(FarmerRecord),
            ios::beg
        );

        if (file.read(
                reinterpret_cast<char*>(&record),
                sizeof(FarmerRecord)
            ))
        {
            record.name[99] = '\0';
            record.contact[19] = '\0';

            cout << "\n------ SAVED FARMER RECORD (seekg) ------";
            cout << "\nFarmer ID: " << record.farmerID;
            cout << "\nName: " << record.name;
            cout << "\nContact: " << record.contact;
            cout << "\nTotal Milk: " << record.totalMilk;
            cout << "\nTotal Payment: Rs. " << record.totalPayment;
            cout << "\n-----------------------------------------\n";
        }
        else
        {
            cout << "\nUnable to read the saved farmer record!\n";
        }

        file.close();

        cout << "\n----------- MILK DELIVERY HISTORY -----------\n";
        displayCollectionHeading();

        bool found = false;

        for (int i = 0; i < collectionCount; i++)
        {
            if (collections[i].farmerID == id)
            {
                displayCollectionRecord(collections[i]);
                found = true;
            }
        }

        if (!found)
            cout << "No milk deliveries recorded for this farmer.\n";
    }

    // Update farmer name and contact using seekp()
    void updateFarmer()
    {
        int id;

        if (!readFarmerID(id))
            return;

        int index = findFarmerIndex(id);

        if (index == -1)
        {
            cout << "\nFarmer not found!\n";
            return;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        string newName;
        string newContact;

        cout << "Enter Updated Farmer Name: ";
        getline(cin, newName);

        if (newName.empty() || newName.length() > 99)
        {
            cout << "\nName must contain 1 to 99 characters.\n";
            return;
        }

        bool validName = false;

        for (char ch : newName)
        {
            if (!isspace(static_cast<unsigned char>(ch)))
            {
                validName = true;
                break;
            }
        }

        if (!validName)
        {
            cout << "\nName cannot contain only spaces.\n";
            return;
        }

        cout << "Enter Updated 10-digit Contact Number: ";
        getline(cin, newContact);

        if (newContact.length() != 10)
        {
            cout << "\nContact number must contain exactly 10 digits.\n";
            return;
        }

        for (char ch : newContact)
        {
            if (!isdigit(static_cast<unsigned char>(ch)))
            {
                cout << "\nContact number must contain digits only.\n";
                return;
            }
        }

        // Keep the old details in case saving fails.
        DairyAccount oldAccount(farmers[index]);

        farmers[index].name = newName;
        farmers[index].contact = newContact;

        // saveFarmerRecord() uses seekp() to overwrite this fixed-size record.
        if (saveFarmerRecord(index))
        {
            cout << "\nFarmer details updated successfully!\n";
        }
        else
        {
            farmers[index] = oldAccount;
            cout << "\nUpdate failed. Previous details restored.\n";
        }
    }

    // Display all registered farmers
    void displayAllFarmers() const
    {
        if (farmerCount == 0)
        {
            cout << "\nNo farmer records available!\n";
            return;
        }

        for (int i = 0; i < farmerCount; i++)
            farmers[i].displayDetails();

        cout << "\nTotal Registered Farmers: "
             << DairyAccount::getAccountCount() << '\n';
    }

    // Record a new milk delivery
    void addMilkCollection()
    {
        if (collectionCount >= MAX_COLLECTIONS)
        {
            cout << "\nMaximum collection record limit reached!\n";
            return;
        }

        int farmerID;

        if (!readFarmerID(farmerID))
            return;

        int index = findFarmerIndex(farmerID);

        if (index == -1)
        {
            cout << "\nFarmer not found. Register the farmer first.\n";
            return;
        }

        cout << "\nFarmer Name: " << farmers[index].name << '\n';

        cout << "\n1. Cow Milk";
        cout << "\n2. Buffalo Milk";
        cout << "\nSelect Milk Type: ";

        int typeChoice;

        if (!(cin >> typeChoice) ||
            (typeChoice != 1 && typeChoice != 2))
        {
            cout << "\nInvalid milk type selection.\n";

            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            return;
        }

        string type = (typeChoice == 1) ? "Cow" : "Buffalo";

        double quantity;

        if (!readPositiveAmount(quantity, "Enter Quantity (litres): "))
            return;

        double fat;

        cout << "Enter Fat Percentage: ";

        if (!(cin >> fat) || !isfinite(fat) || fat <= 0 || fat > 15)
        {
            cout << "\nFat percentage must be greater than 0 and at most 15.\n";

            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            return;
        }

        cout << "\n1. Morning";
        cout << "\n2. Evening";
        cout << "\nSelect Collection Shift: ";

        int shiftChoice;

        if (!(cin >> shiftChoice) ||
            (shiftChoice != 1 && shiftChoice != 2))
        {
            cout << "\nInvalid shift selection.\n";

            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            return;
        }

        string shift = (shiftChoice == 1) ? "Morning" : "Evening";

        string date;

        cout << "Enter Date (YYYY-MM-DD): ";
        cin >> date;

        if (!validDate(date))
        {
            cout << "\nInvalid date format or basic date values.\n";
            return;
        }

        double rate = calculateRate(type, fat);
        double payment = round(quantity * rate * 100) / 100;

        CollectionRecord record{};

        record.collectionID = nextCollectionID;
        record.farmerID = farmerID;

        copyText(record.milkType, type, 12);
        copyText(record.date, date, 11);
        copyText(record.shift, shift, 10);

        record.quantity = quantity;
        record.fatPercentage = fat;
        record.ratePerLitre = rate;
        record.totalPayment = payment;

        // Keep a copy so the in-memory account can be restored
        // if saving the collection record fails.
        DairyAccount oldAccount(farmers[index]);

        // Save the collection first.
        if (!saveCollectionRecord(record))
        {
            cout << "\nCollection could not be saved. No account totals changed.\n";
            return;
        }

        // Update the farmer's cumulative totals.
        farmers[index].addDelivery(quantity, payment);

        if (!saveFarmerRecord(index))
        {
            // Restore the in-memory values if the farmer file update fails.
            farmers[index] = oldAccount;

            cout << "\nThe collection record was appended, but the farmer "
                 << "summary could not be updated.\n";
            cout << "Check the data files before recording another delivery.\n";
            return;
        }

        collections[collectionCount] = record;

        collectionCount++;
        nextCollectionID++;

        cout << fixed << setprecision(2);

        cout << "\n========== MILK COLLECTION RECEIPT ==========";
        cout << "\nCollection ID: " << record.collectionID;
        cout << "\nFarmer Name: " << farmers[index].name;
        cout << "\nMilk Type: " << type;
        cout << "\nQuantity: " << quantity << " litres";
        cout << "\nFat Percentage: " << fat << "%";
        cout << "\nRate per Litre: Rs. " << rate;
        cout << "\nTotal Payment: Rs. " << payment;
        cout << "\nDate: " << date;
        cout << "\nShift: " << shift;
        cout << "\n==============================================\n";
    }

    // Display all milk collection records
    void displayAllCollections() const
    {
        if (collectionCount == 0)
        {
            cout << "\nNo milk collection records available!\n";
            return;
        }

        cout << "\n---------------- ALL MILK COLLECTIONS ----------------\n";

        displayCollectionHeading();

        for (int i = 0; i < collectionCount; i++)
            displayCollectionRecord(collections[i]);
    }

    // Display farmer-wise payment summaries
    void farmerPaymentSummary() const
    {
        if (farmerCount == 0)
        {
            cout << "\nNo farmer records available!\n";
            return;
        }

        cout << "\n--------------- FARMER PAYMENT SUMMARIES ---------------\n";

        for (int i = 0; i < farmerCount; i++)
            displayFarmerSummary(farmers[i]);
    }

    // Display daily collection summary
    void dailyCollectionSummary()
    {
        string date;

        cout << "Enter Date (YYYY-MM-DD): ";
        cin >> date;

        if (!validDate(date))
        {
            cout << "\nInvalid date format or basic date values.\n";
            return;
        }

        double cowMilk = 0.0;
        double buffaloMilk = 0.0;
        double totalPayment = 0.0;

        int deliveries = 0;

        for (int i = 0; i < collectionCount; i++)
        {
            if (date == collections[i].date)
            {
                if (string(collections[i].milkType) == "Cow")
                    cowMilk += collections[i].quantity;
                else
                    buffaloMilk += collections[i].quantity;

                totalPayment += collections[i].totalPayment;
                deliveries++;
            }
        }

        cout << fixed << setprecision(2);

        cout << "\n------------- DAILY COLLECTION SUMMARY -------------";
        cout << "\nDate: " << date;
        cout << "\nTotal Deliveries: " << deliveries;
        cout << "\nCow Milk: " << cowMilk << " litres";
        cout << "\nBuffalo Milk: " << buffaloMilk << " litres";
        cout << "\nTotal Milk Collected: "
             << cowMilk + buffaloMilk << " litres";
        cout << "\nTotal Payment Payable: Rs. " << totalPayment;
        cout << "\n-----------------------------------------------------\n";
    }

    // Display overall cooperative summary
    void cooperativeSummary() const
    {
        double totalMilk = 0.0;
        double totalPayment = 0.0;

        for (int i = 0; i < farmerCount; i++)
        {
            totalMilk += farmers[i].totalMilk;
            totalPayment += farmers[i].totalPayment;
        }

        cout << fixed << setprecision(2);

        cout << "\n------------- COOPERATIVE SUMMARY -------------";
        cout << "\nRegistered Farmers: " << farmerCount;
        cout << "\nMilk Collection Records: " << collectionCount;
        cout << "\nTotal Milk Supplied: " << totalMilk << " litres";
        cout << "\nTotal Payment Payable: Rs. " << totalPayment;
        cout << "\n------------------------------------------------\n";
    }

    // Main menu
    void run()
    {
        int choice;

        do
        {
            cout << "\n================================================";
            cout << "\n       DAIRY COOPERATIVE PAYMENT CALCULATOR";
            cout << "\n================================================";
            cout << "\n1. Register New Farmer";
            cout << "\n2. View Farmer Details and Delivery History";
            cout << "\n3. Display All Farmers";
            cout << "\n4. Record Milk Collection";
            cout << "\n5. Display All Milk Collections";
            cout << "\n6. Farmer-wise Payment Summary";
            cout << "\n7. Daily Collection Summary";
            cout << "\n8. Overall Cooperative Summary";
            cout << "\n9. Update Farmer Details";
            cout << "\n0. Exit";
            cout << "\n\nEnter your choice: ";

            if (!(cin >> choice))
            {
                cout << "\nInvalid input! Enter a number.\n";

                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                continue;
            }

            switch (choice)
            {
                case 1:
                    addFarmer();
                    break;

                case 2:
                    viewFarmer();
                    break;

                case 3:
                    displayAllFarmers();
                    break;

                case 4:
                    addMilkCollection();
                    break;

                case 5:
                    displayAllCollections();
                    break;

                case 6:
                    farmerPaymentSummary();
                    break;

                case 7:
                    dailyCollectionSummary();
                    break;

                case 8:
                    cooperativeSummary();
                    break;

                case 9:
                    updateFarmer();
                    break;

                case 0:
                    cout << "\nThank you for using Dairy Cooperative Payment Calculator!\n";
                    break;

                default:
                    cout << "\nInvalid choice! Try again.\n";
            }

        } while (choice != 0);
    }
};


// ======================================================
// MAIN FUNCTION
// ======================================================

int main()
{
    DairyCooperative dairy;

    dairy.run();

    return 0;
}
