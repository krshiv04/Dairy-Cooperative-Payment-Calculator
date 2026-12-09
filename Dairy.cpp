#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <list>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <cstring>
#include <exception>
using namespace std;

const string FARMER_FILE = "DairyFarmers.dat";
const string COLLECTION_FILE = "MilkCollections.dat";

// Keep these structures unchanged for Phase 2/3 binary-file compatibility.
struct FarmerRecord {
    int id;
    char name[100], contact[20];
    double milk, payment;
    int deliveries;
};

struct CollectionRecord {
    int collectionID, farmerID;
    char type[12], date[11], shift[10];
    double quantity, fat, rate, payment;
};

// Custom exception
class DairyException : public exception {
    string message;
public:
    DairyException(string msg) : message(msg) {}
    const char* what() const noexcept override { return message.c_str(); }
};

void check(bool condition, const string& message) {
    if (!condition) throw DairyException(message);
}

// Function template for validated input
template <class T>
T getInput(const string& prompt) {
    T value;
    cout << prompt;
    if (!(cin >> value)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        throw DairyException("Invalid input. Please enter the correct value.");
    }
    return value;
}

// Class template used for generic record counting
template <class T>
class RecordCounter {
public:
    static size_t count(const T& records) { return records.size(); }
};

// Abstract base class
class MilkCollection {
protected:
    double quantity, fat;
public:
    MilkCollection(double q, double f) : quantity(q), fat(f) {}
    virtual double calculateRate() const = 0;
    virtual string getType() const = 0;
    virtual ~MilkCollection() {}
    double getPayment() const { return quantity * calculateRate(); }
};

class CowCollection : public MilkCollection {
public:
    CowCollection(double q, double f) : MilkCollection(q, f) {}
    double calculateRate() const override {
        if (fat < 3.25) return 30;
        if (fat < 3.75) return 32;
        return 35;
    }
    string getType() const override { return "Cow"; }
};

class BuffaloCollection : public MilkCollection {
public:
    BuffaloCollection(double q, double f) : MilkCollection(q, f) {}
    double calculateRate() const override {
        if (fat < 6.25) return 45;
        if (fat < 6.75) return 48;
        return 52;
    }
    string getType() const override { return "Buffalo"; }
};

class DairyAccount {
private:
    int id;
    string name, contact;
    double totalMilk, totalPayment;
    int deliveries;
    static int accountCount;

public:
    DairyAccount() : id(0), totalMilk(0), totalPayment(0), deliveries(0) {}
    DairyAccount(int i, string n, string c)
        : id(i), name(n), contact(c), totalMilk(0), totalPayment(0), deliveries(0) {}
    DairyAccount(const DairyAccount& a)
        : id(a.id), name(a.name), contact(a.contact), totalMilk(a.totalMilk),
          totalPayment(a.totalPayment), deliveries(a.deliveries) {}
    ~DairyAccount() {}

    DairyAccount& operator=(const DairyAccount& a) {
        if (this != &a) {
            id = a.id; name = a.name; contact = a.contact;
            totalMilk = a.totalMilk; totalPayment = a.totalPayment;
            deliveries = a.deliveries;
        }
        return *this;
    }

    friend ostream& operator<<(ostream& out, const DairyAccount& a) {
        out << "\nFarmer ID: " << a.id << "\nName: " << a.name
            << "\nContact: " << a.contact << "\nTotal Milk: " << a.totalMilk
            << "\nTotal Payment: Rs. " << a.totalPayment
            << "\nDeliveries: " << a.deliveries << '\n';
        return out;
    }

    friend istream& operator>>(istream& in, DairyAccount& a) {
        cout << "Enter Farmer ID: "; in >> a.id;
        cout << "Enter Farmer Name: "; in >> a.name;
        cout << "Enter Contact Number: "; in >> a.contact;
        return in;
    }

    bool operator==(const DairyAccount& a) const { return id == a.id; }
    bool operator<(const DairyAccount& a) const { return totalPayment < a.totalPayment; }
    friend double operator+(const DairyAccount& a, const DairyAccount& b) {
        return a.totalMilk + b.totalMilk;
    }
    operator double() const { return totalPayment; }

    void addDelivery(double q, double p) {
        totalMilk += q; totalPayment += p; deliveries++;
    }
    int getID() const { return id; }
    double getMilk() const { return totalMilk; }
    static void updateCount(int n) { accountCount += n; }
    static int getCount() { return accountCount; }

    friend class DairyCooperative;
};

int DairyAccount::accountCount = 0;

class DairyCooperative {
private:
    vector<DairyAccount> farmers;
    list<CollectionRecord> collections;
    int nextID = 1001;

    int findFarmer(int id) const {
        auto it = find_if(farmers.begin(), farmers.end(),
            [id](const DairyAccount& f) { return f.getID() == id; });
        return it == farmers.end() ? -1 : int(it - farmers.begin());
    }

    list<CollectionRecord>::iterator findCollection(int id) {
        return find_if(collections.begin(), collections.end(),
            [id](const CollectionRecord& r) { return r.collectionID == id; });
    }

    void copyText(char dest[], const string& src, int size) const {
        strncpy(dest, src.c_str(), size - 1);
        dest[size - 1] = '\0';
    }

    FarmerRecord makeFarmerRecord(int i) const {
        FarmerRecord r{};
        r.id = farmers[i].id;
        copyText(r.name, farmers[i].name, 100);
        copyText(r.contact, farmers[i].contact, 20);
        r.milk = farmers[i].totalMilk;
        r.payment = farmers[i].totalPayment;
        r.deliveries = farmers[i].deliveries;
        return r;
    }

    bool saveFarmer(int i) {
        fstream file(FARMER_FILE, ios::in | ios::out | ios::binary);
        if (!file) {
            ofstream create(FARMER_FILE, ios::binary);
            create.close();
            file.open(FARMER_FILE, ios::in | ios::out | ios::binary);
        }
        if (!file) return false;
        FarmerRecord r = makeFarmerRecord(i);
        file.seekp(i * sizeof(FarmerRecord), ios::beg);
        file.write(reinterpret_cast<char*>(&r), sizeof(r));
        return file.good();
    }

    bool rewriteFarmers() {
        ofstream file(FARMER_FILE, ios::binary | ios::trunc);
        if (!file) return false;
        for (int i = 0; i < (int)farmers.size(); i++) {
            FarmerRecord r = makeFarmerRecord(i);
            file.write(reinterpret_cast<char*>(&r), sizeof(r));
        }
        return file.good();
    }

    bool rewriteCollections() {
        ofstream file(COLLECTION_FILE, ios::binary | ios::trunc);
        if (!file) return false;
        for (const auto& r : collections)
            file.write(reinterpret_cast<const char*>(&r), sizeof(r));
        return file.good();
    }

    void loadData() {
        ifstream f(FARMER_FILE, ios::binary);
        FarmerRecord r;
        while (f.read(reinterpret_cast<char*>(&r), sizeof(r))) {
            r.name[99] = '\0'; r.contact[19] = '\0';
            DairyAccount a(r.id, r.name, r.contact);
            a.totalMilk = r.milk; a.totalPayment = r.payment;
            a.deliveries = r.deliveries;
            farmers.push_back(a);
            DairyAccount::updateCount(1);
        }

        ifstream c(COLLECTION_FILE, ios::binary);
        CollectionRecord cr;
        while (c.read(reinterpret_cast<char*>(&cr), sizeof(cr))) {
            collections.push_back(cr);
            if (cr.collectionID >= nextID) nextID = cr.collectionID + 1;
        }
    }

    void recalculateFarmer(int id) {
        int i = findFarmer(id);
        if (i == -1) return;
        farmers[i].totalMilk = farmers[i].totalPayment = 0;
        farmers[i].deliveries = 0;
        for (const auto& r : collections) {
            if (r.farmerID == id) farmers[i].addDelivery(r.quantity, r.payment);
        }
    }

    double rateFor(const string& type, double fat) const {
        if (type == "Cow") {
            if (fat < 3.25) return 30;
            if (fat < 3.75) return 32;
            return 35;
        }
        if (fat < 6.25) return 45;
        if (fat < 6.75) return 48;
        return 52;
    }

    void validateFarmer(const DairyAccount& a) const {
        check(a.id > 0, "Farmer ID must be positive.");
        check(!a.name.empty(), "Farmer name cannot be empty.");
        check(a.contact.length() == 10, "Contact number must contain 10 digits.");
        check(all_of(a.contact.begin(), a.contact.end(), ::isdigit),
              "Contact number must contain digits only.");
    }

    void validateCollection(const CollectionRecord& r) const {
        check(r.quantity > 0, "Milk quantity must be greater than zero.");
        check(r.fat > 0 && r.fat <= 15, "Fat percentage must be between 0 and 15.");
        check(string(r.type) == "Cow" || string(r.type) == "Buffalo", "Invalid milk type.");
        check(strlen(r.date) == 10, "Date must use YYYY-MM-DD format.");
        check(string(r.shift) == "Morning" || string(r.shift) == "Evening",
              "Shift must be Morning or Evening.");
    }

    void readCollectionDetails(CollectionRecord& r) {
        int choice = getInput<int>("1. Cow Milk  2. Buffalo Milk: ");
        check(choice == 1 || choice == 2, "Select Cow or Buffalo milk.");
        copyText(r.type, choice == 1 ? "Cow" : "Buffalo", 12);
        r.quantity = getInput<double>("Enter Quantity (litres): ");
        r.fat = getInput<double>("Enter Fat Percentage: ");
        string date = getInput<string>("Enter Date (YYYY-MM-DD): ");
        string shift = getInput<string>("Enter Shift (Morning/Evening): ");
        check(date.length() == 10, "Date must contain exactly 10 characters.");
        check(shift == "Morning" || shift == "Evening", "Shift must be Morning or Evening.");
        copyText(r.date, date, 11);
        copyText(r.shift, shift, 10);
        validateCollection(r);
        r.rate = rateFor(r.type, r.fat);
        r.payment = r.quantity * r.rate;
    }

    void showCollection(const CollectionRecord& r) const {
        cout << "\nCollection ID: " << r.collectionID
             << "\nFarmer ID: " << r.farmerID << "\nMilk Type: " << r.type
             << "\nQuantity: " << r.quantity << "\nFat: " << r.fat
             << "\nRate: Rs. " << r.rate << "\nPayment: Rs. " << r.payment
             << "\nDate: " << r.date << "\nShift: " << r.shift << '\n';
    }

    bool copyFile(const string& source, const string& destination) {
        ifstream in(source, ios::binary);
        if (!in) return false;
        ofstream out(destination, ios::binary | ios::trunc);
        if (!out) return false;
        out << in.rdbuf();
        return in.good() || in.eof() ? out.good() : false;
    }

public:
    DairyCooperative() { loadData(); }

    // CREATE farmer
    void addFarmer() {
        DairyAccount a;
        cin >> a;
        check(bool(cin), "Invalid farmer input.");
        validateFarmer(a);
        check(findFarmer(a.id) == -1, "Farmer ID already exists.");
        farmers.push_back(a);
        if (saveFarmer((int)farmers.size() - 1)) {
            DairyAccount::updateCount(1);
            cout << "\nFarmer registered successfully!\n";
        } else {
            farmers.pop_back();
            throw DairyException("Could not save farmer record.");
        }
    }

    // READ farmer and delivery history
    void viewFarmer() {
        int id = getInput<int>("Enter Farmer ID: ");
        int i = findFarmer(id);
        check(i != -1, "Farmer not found.");
        cout << farmers[i] << "\nMilk Collection History:";
        bool found = false;
        for (const auto& r : collections)
            if (r.farmerID == id) { showCollection(r); found = true; }
        if (!found) cout << "\nNo collections found.\n";
    }

    void displayFarmers() {
        if (farmers.empty()) { cout << "\nNo farmers available!\n"; return; }
        for (const auto& f : farmers) cout << f;
        showCount("Total Farmers", farmers);
    }

    // UPDATE farmer
    void updateFarmer() {
        int id = getInput<int>("Enter Farmer ID: ");
        int i = findFarmer(id);
        check(i != -1, "Farmer not found.");
        cout << farmers[i];
        string name = getInput<string>("Enter New Name: ");
        string contact = getInput<string>("Enter New Contact: ");
        DairyAccount updated = farmers[i];
        updated.name = name; updated.contact = contact;
        validateFarmer(updated);
        char confirm = getInput<char>("Confirm update? (Y/N): ");
        if (confirm != 'Y' && confirm != 'y') { cout << "\nUpdate cancelled.\n"; return; }
        string oldName = farmers[i].name, oldContact = farmers[i].contact;
        farmers[i].name = name; farmers[i].contact = contact;
        if (saveFarmer(i)) cout << "\nFarmer updated successfully!\n";
        else {
            farmers[i].name = oldName; farmers[i].contact = oldContact;
            throw DairyException("Update failed; old details restored.");
        }
    }

    // DELETE farmer and associated collections
    void deleteFarmer() {
        int id = getInput<int>("Enter Farmer ID to delete: ");
        int i = findFarmer(id);
        check(i != -1, "Farmer not found.");
        char confirm = getInput<char>("Delete farmer and all collection history? (Y/N): ");
        if (confirm != 'Y' && confirm != 'y') { cout << "\nDeletion cancelled.\n"; return; }
        farmers.erase(farmers.begin() + i);
        collections.remove_if([id](const CollectionRecord& r) { return r.farmerID == id; });
        DairyAccount::updateCount(-1);
        check(rewriteFarmers() && rewriteCollections(), "Could not rewrite data files after deletion.");
        cout << "\nFarmer and associated collections deleted.\n";
    }

    // CREATE collection
    void addCollection() {
        int id = getInput<int>("Enter Farmer ID: ");
        int i = findFarmer(id);
        check(i != -1, "Farmer not found. Register the farmer first.");
        CollectionRecord r{};
        r.collectionID = nextID; r.farmerID = id;
        readCollectionDetails(r);

        MilkCollection* milk = nullptr;
        if (string(r.type) == "Cow") milk = new CowCollection(r.quantity, r.fat);
        else milk = new BuffaloCollection(r.quantity, r.fat);
        r.rate = milk->calculateRate();
        r.payment = milk->getPayment();
        string type = milk->getType();
        delete milk;

        ofstream file(COLLECTION_FILE, ios::binary | ios::app);
        check(bool(file), "Unable to open collection file.");
        file.write(reinterpret_cast<char*>(&r), sizeof(r));
        check(bool(file), "Unable to save collection.");
        file.close();

        collections.push_back(r);
        recalculateFarmer(id);
        if (!saveFarmer(i)) {
            collections.pop_back();
            recalculateFarmer(id);
            rewriteCollections();
            throw DairyException("Could not update farmer totals; collection was rolled back.");
        }
        nextID++;
        cout << fixed << setprecision(2) << "\nCollection saved. " << type
             << " rate: Rs. " << r.rate << "/litre; Payment: Rs. " << r.payment << '\n';
    }

    // READ collections
    void displayCollections() const {
        if (collections.empty()) { cout << "\nNo collection records.\n"; return; }
        for (const auto& r : collections) showCollection(r);
        showCount("Total Collections", collections);
    }

    void viewCollection() {
        int id = getInput<int>("Enter Collection ID: ");
        auto it = findCollection(id);
        check(it != collections.end(), "Collection record not found.");
        showCollection(*it);
    }

    // UPDATE collection
    void updateCollection() {
        int id = getInput<int>("Enter Collection ID to update: ");
        auto it = findCollection(id);
        check(it != collections.end(), "Collection record not found.");
        CollectionRecord old = *it, updated = old;
        cout << "\nExisting record:";
        showCollection(old);
        updated.farmerID = getInput<int>("Enter Farmer ID: ");
        check(findFarmer(updated.farmerID) != -1, "Farmer not found.");
        readCollectionDetails(updated);
        char confirm = getInput<char>("Confirm update? (Y/N): ");
        if (confirm != 'Y' && confirm != 'y') { cout << "\nUpdate cancelled.\n"; return; }
        *it = updated;
        recalculateFarmer(old.farmerID);
        if (updated.farmerID != old.farmerID) recalculateFarmer(updated.farmerID);
        int oldIndex = findFarmer(old.farmerID), newIndex = findFarmer(updated.farmerID);
        if (!rewriteCollections() || (oldIndex != -1 && !saveFarmer(oldIndex)) ||
            (newIndex != -1 && !saveFarmer(newIndex))) {
            *it = old;
            recalculateFarmer(old.farmerID);
            if (updated.farmerID != old.farmerID) recalculateFarmer(updated.farmerID);
            rewriteCollections();
            if (oldIndex != -1) saveFarmer(oldIndex);
            if (newIndex != -1) saveFarmer(newIndex);
            throw DairyException("Update failed; previous collection restored.");
        }
        cout << "\nCollection updated successfully.\n";
    }

    // DELETE collection
    void deleteCollection() {
        int id = getInput<int>("Enter Collection ID to delete: ");
        auto it = findCollection(id);
        check(it != collections.end(), "Collection record not found.");
        int farmerID = it->farmerID;
        showCollection(*it);
        char confirm = getInput<char>("Confirm deletion? (Y/N): ");
        if (confirm != 'Y' && confirm != 'y') { cout << "\nDeletion cancelled.\n"; return; }
        CollectionRecord old = *it;
        collections.erase(it);
        recalculateFarmer(farmerID);
        int i = findFarmer(farmerID);
        if (!rewriteCollections() || (i != -1 && !saveFarmer(i))) {
            collections.push_back(old);
            recalculateFarmer(farmerID);
            rewriteCollections();
            if (i != -1) saveFarmer(i);
            throw DairyException("Deletion failed; previous record restored.");
        }
        cout << "\nCollection deleted successfully.\n";
    }

    // STL sort() and overloaded operator<
    void sortFarmersByPayment() {
        vector<DairyAccount> sorted = farmers;
        sort(sorted.begin(), sorted.end());
        cout << "\nFarmers sorted by total payment (low to high):\n";
        for (const auto& f : sorted) cout << f;
    }

    // Function template
    template <class T>
    void showCount(const string& label, const T& records) const {
        cout << "\n" << label << ": " << RecordCounter<T>::count(records) << '\n';
    }

    void summary() const {
        double milk = 0, payment = 0;
        for (const auto& f : farmers) { milk += f.getMilk(); payment += static_cast<double>(f); }
        int cowCount = count_if(collections.begin(), collections.end(),
            [](const CollectionRecord& r) { return string(r.type) == "Cow"; });
        int buffaloCount = count_if(collections.begin(), collections.end(),
            [](const CollectionRecord& r) { return string(r.type) == "Buffalo"; });
        cout << fixed << setprecision(2)
             << "\nTotal Farmers: " << farmers.size()
             << "\nTotal Collections: " << collections.size()
             << "\nCow Collections: " << cowCount
             << "\nBuffalo Collections: " << buffaloCount
             << "\nTotal Milk: " << milk << " litres"
             << "\nTotal Payment: Rs. " << payment << '\n';
    }

    // Advanced feature 1: binary backup
    void backupFiles() {
        check(copyFile(FARMER_FILE, FARMER_FILE + ".bak"), "Farmer backup failed.");
        check(copyFile(COLLECTION_FILE, COLLECTION_FILE + ".bak"), "Collection backup failed.");
        cout << "\nBackup created: DairyFarmers.dat.bak and MilkCollections.dat.bak\n";
    }

    // Advanced feature 2: CSV export
    void exportCSV() const {
        ofstream f("DairyFarmers.csv");
        check(bool(f), "Could not create DairyFarmers.csv.");
        f << "FarmerID,Name,Contact,TotalMilk,TotalPayment,Deliveries\n";
        for (const auto& a : farmers)
            f << a.id << ',' << a.name << ',' << a.contact << ','
              << a.totalMilk << ',' << a.totalPayment << ',' << a.deliveries << '\n';
        f.close();

        ofstream c("MilkCollections.csv");
        check(bool(c), "Could not create MilkCollections.csv.");
        c << "CollectionID,FarmerID,MilkType,Quantity,Fat,Rate,Payment,Date,Shift\n";
        for (const auto& r : collections)
            c << r.collectionID << ',' << r.farmerID << ',' << r.type << ','
              << r.quantity << ',' << r.fat << ',' << r.rate << ','
              << r.payment << ',' << r.date << ',' << r.shift << '\n';
        cout << "\nCSV files exported successfully.\n";
    }

    void run() {
        int ch;
        do {
            cout << "\n===== DAIRY COOPERATIVE PAYMENT CALCULATOR ====="
                 << "\n1. Register Farmer       2. View Farmer"
                 << "\n3. Display Farmers       4. Record Milk Collection"
                 << "\n5. Display Collections   6. Update Farmer"
                 << "\n7. Delete Farmer         8. Update Collection"
                 << "\n9. Delete Collection     10. View Collection"
                 << "\n11. Sort Farmers by Payment"
                 << "\n12. Cooperative Summary  13. Backup Data Files"
                 << "\n14. Export CSV           0. Exit"
                 << "\nEnter Choice: ";
            if (!(cin >> ch)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "\nInvalid menu input!\n";
                continue;
            }
            try {
                switch (ch) {
                    case 1: addFarmer(); break;
                    case 2: viewFarmer(); break;
                    case 3: displayFarmers(); break;
                    case 4: addCollection(); break;
                    case 5: displayCollections(); break;
                    case 6: updateFarmer(); break;
                    case 7: deleteFarmer(); break;
                    case 8: updateCollection(); break;
                    case 9: deleteCollection(); break;
                    case 10: viewCollection(); break;
                    case 11: sortFarmersByPayment(); break;
                    case 12: summary(); break;
                    case 13: backupFiles(); break;
                    case 14: exportCSV(); break;
                    case 0: cout << "\nThank you for using the system!\n"; break;
                    default: cout << "\nInvalid choice!\n";
                }
            } catch (const DairyException& e) {
                cout << "\nError: " << e.what() << '\n';
            } catch (const exception& e) {
                cout << "\nUnexpected error: " << e.what() << '\n';
            }
        } while (ch != 0);
    }
};

int main() {
    try {
        DairyCooperative dairy;
        dairy.run();
    } catch (const exception& e) {
        cout << "Application error: " << e.what() << '\n';
    }
    return 0;
}
