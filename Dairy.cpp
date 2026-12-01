#include <iostream>
#include <string>
#include <fstream>
#include <iomanip>
#include <vector>
#include <limits>
#include <cmath>
using namespace std;

const string FARMER_FILE = "DairyFarmers.dat";
const string COLLECTION_FILE = "MilkCollections.dat";

// Binary file structures (same layout as Phase 2)
struct FarmerRecord
{
    int id;
    char name[100], contact[20];
    double milk, payment;
    int deliveries;
};

struct CollectionRecord
{
    int collectionID, farmerID;
    char type[12], date[11], shift[10];
    double quantity, fat, rate, payment;
};


// BASE CLASS
class MilkCollection
{
protected:
    double quantity, fat;

public:
    MilkCollection(double q, double f) : quantity(q), fat(f) {}

    virtual double calculateRate() const = 0;
    virtual string getType() const = 0;

    virtual ~MilkCollection() {}

    double getPayment() const
    {
        return quantity * calculateRate();
    }
};


// DERIVED CLASS 1
class CowCollection : public MilkCollection
{
public:
    CowCollection(double q, double f) : MilkCollection(q, f) {}

    double calculateRate() const override
    {
        if (fat < 3.25) return 30;
        if (fat < 3.75) return 32;
        return 35;
    }

    string getType() const override { return "Cow"; }
};


// DERIVED CLASS 2
class BuffaloCollection : public MilkCollection
{
public:
    BuffaloCollection(double q, double f) : MilkCollection(q, f) {}

    double calculateRate() const override
    {
        if (fat < 6.25) return 45;
        if (fat < 6.75) return 48;
        return 52;
    }

    string getType() const override { return "Buffalo"; }
};


// FARMER ACCOUNT CLASS
class DairyAccount
{
private:
    int id;
    string name, contact;
    double totalMilk, totalPayment;
    int deliveries;

    static int accountCount;

public:
    DairyAccount() : id(0), totalMilk(0), totalPayment(0), deliveries(0) {}

    DairyAccount(int i, string n, string c)
        : id(i), name(n), contact(c),
          totalMilk(0), totalPayment(0), deliveries(0) {}

    DairyAccount(const DairyAccount &a)
        : id(a.id), name(a.name), contact(a.contact),
          totalMilk(a.totalMilk), totalPayment(a.totalPayment),
          deliveries(a.deliveries) {}

    ~DairyAccount() {}

    // Assignment operator
    DairyAccount& operator=(const DairyAccount &a)
    {
        if (this != &a)
        {
            id = a.id;
            name = a.name;
            contact = a.contact;
            totalMilk = a.totalMilk;
            totalPayment = a.totalPayment;
            deliveries = a.deliveries;
        }
        return *this;
    }

    // Output operator
    friend ostream& operator<<(ostream &out, const DairyAccount &a)
    {
        out << "\nFarmer ID: " << a.id
            << "\nName: " << a.name
            << "\nContact: " << a.contact
            << "\nTotal Milk: " << a.totalMilk
            << "\nTotal Payment: Rs. " << a.totalPayment
            << "\nDeliveries: " << a.deliveries << '\n';

        return out;
    }

    // Input operator
    friend istream& operator>>(istream &in, DairyAccount &a)
    {
        cout << "Enter Farmer ID: ";
        in >> a.id;
        cout << "Enter Farmer Name: ";
        in >> a.name;
        cout << "Enter Contact Number: ";
        in >> a.contact;
        return in;
    }

    // Comparison operators
    bool operator==(const DairyAccount &a) const
    {
        return id == a.id;
    }

    bool operator<(const DairyAccount &a) const
    {
        return totalPayment < a.totalPayment;
    }

    // Additional operator: adds total milk of two farmers
    friend double operator+(const DairyAccount &a, const DairyAccount &b)
    {
        return a.totalMilk + b.totalMilk;
    }

    // Type conversion: account to total payment
    operator double() const
    {
        return totalPayment;
    }

    void addDelivery(double q, double p)
    {
        totalMilk += q;
        totalPayment += p;
        deliveries++;
    }

    int getID() const { return id; }
    double getMilk() const { return totalMilk; }

    static void updateCount(int n)
    {
        accountCount += n;
    }

    static int getCount()
    {
        return accountCount;
    }

    friend class DairyCooperative;
};

int DairyAccount::accountCount = 0;


// MAIN COOPERATIVE CLASS
class DairyCooperative
{
private:
    vector<DairyAccount> farmers;
    vector<CollectionRecord> collections;
    int nextID = 1001;

    int findFarmer(int id) const
    {
        for (int i = 0; i < farmers.size(); i++)
            if (farmers[i].getID() == id) return i;

        return -1;
    }

    void copyText(char dest[], string src, int size)
    {
        int i = 0;
        while (i < size - 1 && i < src.length())
        {
            dest[i] = src[i];
            i++;
        }
        dest[i] = '\0';
    }

    FarmerRecord makeFarmerRecord(int i)
    {
        FarmerRecord r{};
        r.id = farmers[i].id;

        copyText(r.name, farmers[i].name, 100);
        copyText(r.contact, farmers[i].contact, 20);

        r.milk = farmers[i].totalMilk;
        r.payment = farmers[i].totalPayment;
        r.deliveries = farmers[i].deliveries;

        return r;
    }

    // Save farmer using seekp()
    bool saveFarmer(int i)
    {
        fstream file(FARMER_FILE, ios::in | ios::out | ios::binary);

        if (!file)
        {
            ofstream create(FARMER_FILE, ios::binary);
            create.close();
            file.open(FARMER_FILE, ios::in | ios::out | ios::binary);
        }

        if (!file) return false;

        FarmerRecord r = makeFarmerRecord(i);

        file.seekp(i * sizeof(FarmerRecord), ios::beg);
        file.write((char*)&r, sizeof(r));

        return file.good();
    }

    // Rewrite all farmer records after deletion
    void rewriteFarmers()
    {
        ofstream file(FARMER_FILE, ios::binary | ios::trunc);

        for (int i = 0; i < farmers.size(); i++)
        {
            FarmerRecord r = makeFarmerRecord(i);
            file.write((char*)&r, sizeof(r));
        }
    }

    void rewriteCollections()
    {
        ofstream file(COLLECTION_FILE, ios::binary | ios::trunc);

        for (auto &r : collections)
            file.write((char*)&r, sizeof(r));
    }

    void loadData()
    {
        ifstream f(FARMER_FILE, ios::binary);
        FarmerRecord r;

        while (f.read((char*)&r, sizeof(r)))
        {
            r.name[99] = '\0';
            r.contact[19] = '\0';

            DairyAccount a(r.id, r.name, r.contact);
            a.totalMilk = r.milk;
            a.totalPayment = r.payment;
            a.deliveries = r.deliveries;

            farmers.push_back(a);
            DairyAccount::updateCount(1);
        }

        f.close();

        ifstream c(COLLECTION_FILE, ios::binary);
        CollectionRecord cr;

        while (c.read((char*)&cr, sizeof(cr)))
        {
            collections.push_back(cr);
            if (cr.collectionID >= nextID)
                nextID = cr.collectionID + 1;
        }
    }

public:

    DairyCooperative()
    {
        loadData();
    }

    // REGISTER FARMER
    void addFarmer()
    {
        DairyAccount a;
        cin >> a;

        if (a.id <= 0 || a.name.empty() || a.contact.length() != 10)
        {
            cout << "\nInvalid farmer details!\n";
            return;
        }

        for (auto &f : farmers)
        {
            if (f == a)
            {
                cout << "\nFarmer ID already exists!\n";
                return;
            }
        }

        farmers.push_back(a);

        if (saveFarmer(farmers.size() - 1))
        {
            DairyAccount::updateCount(1);
            cout << "\nFarmer registered successfully!\n";
        }
        else
        {
            farmers.pop_back();
            cout << "\nRegistration failed!\n";
        }
    }

    // VIEW FARMER
    void viewFarmer()
    {
        int id;
        cout << "Enter Farmer ID: ";
        cin >> id;

        int i = findFarmer(id);

        if (i == -1)
        {
            cout << "\nFarmer not found!\n";
            return;
        }

        cout << farmers[i];

        cout << "\nDelivery History:\n";

        for (auto &r : collections)
        {
            if (r.farmerID == id)
            {
                cout << "\nCollection ID: " << r.collectionID
                     << "\nMilk Type: " << r.type
                     << "\nQuantity: " << r.quantity
                     << "\nPayment: Rs. " << r.payment << '\n';
            }
        }
    }

    // UPDATE FARMER WITH CONFIRMATION
    void updateFarmer()
    {
        int id;
        cout << "Enter Farmer ID: ";
        cin >> id;

        int i = findFarmer(id);

        if (i == -1)
        {
            cout << "\nFarmer not found!\n";
            return;
        }

        string name, contact;

        cout << "Enter New Name: ";
        cin >> name;
        cout << "Enter New Contact: ";
        cin >> contact;

        if (contact.length() != 10)
        {
            cout << "\nInvalid contact number!\n";
            return;
        }

        char confirm;
        cout << "Confirm update? (Y/N): ";
        cin >> confirm;

        if (confirm != 'Y' && confirm != 'y')
        {
            cout << "\nUpdate cancelled!\n";
            return;
        }

        string oldName = farmers[i].name;
        string oldContact = farmers[i].contact;

        farmers[i].name = name;
        farmers[i].contact = contact;

        if (saveFarmer(i))
            cout << "\nFarmer updated successfully!\n";
        else
        {
            farmers[i].name = oldName;
            farmers[i].contact = oldContact;
            cout << "\nUpdate failed. Old details restored!\n";
        }
    }

    // DELETE FARMER WITH CONFIRMATION
    void deleteFarmer()
    {
        int id;
        cout << "Enter Farmer ID to delete: ";
        cin >> id;

        int i = findFarmer(id);

        if (i == -1)
        {
            cout << "\nFarmer not found!\n";
            return;
        }

        char confirm;
        cout << "This will also delete the farmer's collection history.\n";
        cout << "Are you sure? (Y/N): ";
        cin >> confirm;

        if (confirm != 'Y' && confirm != 'y')
        {
            cout << "\nDeletion cancelled!\n";
            return;
        }

        farmers.erase(farmers.begin() + i);

        for (int j = 0; j < collections.size();)
        {
            if (collections[j].farmerID == id)
                collections.erase(collections.begin() + j);
            else
                j++;
        }

        DairyAccount::updateCount(-1);

        rewriteFarmers();
        rewriteCollections();

        cout << "\nFarmer and associated collection records deleted!\n";
    }

    // RECORD MILK COLLECTION
    void addCollection()
    {
        int id, choice;
        double q, fat;

        cout << "Enter Farmer ID: ";
        cin >> id;

        int i = findFarmer(id);

        if (i == -1)
        {
            cout << "\nFarmer not found!\n";
            return;
        }

        cout << "1. Cow Milk\n2. Buffalo Milk\nChoice: ";
        cin >> choice;

        cout << "Enter Quantity: ";
        cin >> q;

        cout << "Enter Fat Percentage: ";
        cin >> fat;

        if (q <= 0 || fat <= 0 || fat > 15 ||
            (choice != 1 && choice != 2))
        {
            cout << "\nInvalid collection details!\n";
            return;
        }

        // Dynamic memory and runtime polymorphism
        MilkCollection *milk;

        if (choice == 1)
            milk = new CowCollection(q, fat);
        else
            milk = new BuffaloCollection(q, fat);

        double rate = milk->calculateRate();
        double payment = milk->getPayment();
        string type = milk->getType();

        CollectionRecord r{};
        r.collectionID = nextID;
        r.farmerID = id;

        copyText(r.type, type, 12);

        cout << "Enter Date (YYYY-MM-DD): ";
        cin >> r.date;

        cout << "Enter Shift (Morning/Evening): ";
        cin >> r.shift;

        r.quantity = q;
        r.fat = fat;
        r.rate = rate;
        r.payment = payment;

        ofstream file(COLLECTION_FILE, ios::binary | ios::app);

        if (!file)
        {
            delete milk;
            cout << "\nUnable to save collection!\n";
            return;
        }

        file.write((char*)&r, sizeof(r));
        file.close();

        collections.push_back(r);

        DairyAccount old = farmers[i];
        farmers[i].addDelivery(q, payment);

        if (saveFarmer(i))
        {
            nextID++;

            cout << fixed << setprecision(2);
            cout << "\nMilk collection recorded successfully!";
            cout << "\nMilk Type: " << type;
            cout << "\nRate per Litre: Rs. " << rate;
            cout << "\nTotal Payment: Rs. " << payment << '\n';
        }
        else
        {
            farmers[i] = old;
            collections.pop_back();
            rewriteCollections();
            cout << "\nUnable to update farmer account!\n";
        }

        delete milk;
    }

    // DISPLAY ALL FARMERS
    void displayFarmers()
    {
        if (farmers.empty())
        {
            cout << "\nNo farmers available!\n";
            return;
        }

        for (auto &f : farmers)
            cout << f;

        cout << "\nTotal Farmers: " << DairyAccount::getCount();
    }

    // DISPLAY ALL COLLECTIONS
    void displayCollections()
    {
        for (auto &r : collections)
        {
            cout << "\nCollection ID: " << r.collectionID
                 << "\nFarmer ID: " << r.farmerID
                 << "\nMilk Type: " << r.type
                 << "\nQuantity: " << r.quantity
                 << "\nFat: " << r.fat
                 << "\nRate: " << r.rate
                 << "\nPayment: Rs. " << r.payment
                 << "\nDate: " << r.date
                 << "\nShift: " << r.shift << '\n';
        }
    }

    // COOPERATIVE SUMMARY
    void summary()
{
    double totalMilk = 0, totalPayment = 0;

    for (auto &f : farmers)
    {
        totalMilk += f.getMilk();
        totalPayment += static_cast<double>(f);
    }

    cout << fixed << setprecision(2);
    cout << "\nTotal Farmers: " << farmers.size();
    cout << "\nTotal Milk: " << totalMilk << " litres";
    cout << "\nTotal Payment: Rs. " << totalPayment << '\n';
}

    // MAIN MENU
    void run()
    {
        int ch;

        do
        {
            cout << "\n===== DAIRY COOPERATIVE PAYMENT CALCULATOR =====";
            cout << "\n1. Register Farmer";
            cout << "\n2. View Farmer";
            cout << "\n3. Display All Farmers";
            cout << "\n4. Record Milk Collection";
            cout << "\n5. Display Collections";
            cout << "\n6. Update Farmer";
            cout << "\n7. Delete Farmer";
            cout << "\n8. Cooperative Summary";
            cout << "\n0. Exit";
            cout << "\nEnter Choice: ";

            if (!(cin >> ch))
            {
                cout << "\nInvalid input!\n";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                continue;
            }

            switch (ch)
            {
                case 1: addFarmer(); break;
                case 2: viewFarmer(); break;
                case 3: displayFarmers(); break;
                case 4: addCollection(); break;
                case 5: displayCollections(); break;
                case 6: updateFarmer(); break;
                case 7: deleteFarmer(); break;
                case 8: summary(); break;
                case 0: cout << "\nThank you!\n"; break;
                default: cout << "\nInvalid choice!\n";
            }

        } while (ch != 0);
    }
};


int main()
{
    DairyCooperative dairy;
    dairy.run();
    return 0;
}