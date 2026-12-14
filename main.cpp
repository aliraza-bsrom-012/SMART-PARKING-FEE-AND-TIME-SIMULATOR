#include <iostream>
#include <string>
#include <limits>
#include <ctime>
using namespace std;

const int MAX_SLOTS = 20;   // total parking capacity

// Time is stored as "minutes since 1 January 1970"
typedef long Stamp;

bool autoTimeMode = true;   // true = computer clock, false = typed by user

/* ==========================================================
   Small helper functions (input, text, time)
   ========================================================== */

// Reads an integer between low and high, repeats until valid
int readInt(string message, int low, int high) {
    int value;
    while (true) {
        cout << message;
        if (cin >> value && value >= low && value <= high) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "  [!] Invalid input. Enter a number from "
             << low << " to " << high << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// Reads a non-empty line of text
string readText(string message) {
    string s;
    while (true) {
        cout << message;
        getline(cin, s);
        if (s.length() > 0) return s;
        cout << "  [!] This field cannot be empty.\n";
    }
}

// Converts text to UPPERCASE (so ab-123 and AB-123 are the same)
string toUpper(string s) {
    for (size_t i = 0; i < s.length(); i++) {
        if (s[i] >= 'a' && s[i] <= 'z')
            s[i] = s[i] - 'a' + 'A';
    }
    return s;
}

// Number -> text (works in old compilers, no to_string)
string toStr(long v) {
    if (v == 0) return "0";
    bool negative = v < 0;
    if (negative) v = -v;
    string s = "";
    while (v > 0) {
        s = char('0' + v % 10) + s;
        v /= 10;
    }
    if (negative) s = "-" + s;
    return s;
}

// Adds spaces on the right so table columns line up
string pad(string s, size_t width) {
    while (s.length() < width) s += ' ';
    return s;
}

// Two digits, e.g. 5 -> "05"
string two(int n) {
    string s = "";
    s += char('0' + (n / 10) % 10);
    s += char('0' + n % 10);
    return s;
}

// ---------- time functions ----------

// Current computer time as a Stamp
Stamp nowStamp() {
    return (Stamp)(time(NULL) / 60);
}

// Typed time (HH:MM today) -> Stamp
Stamp manualStamp(int minutesOfDay) {
    time_t t = time(NULL);
    struct tm day = *localtime(&t);
    day.tm_hour = 0;
    day.tm_min = 0;
    day.tm_sec = 0;
    time_t midnight = mktime(&day);
    return (Stamp)(midnight / 60) + minutesOfDay;
}

// Stamp -> "HH:MM"
string formatTime(Stamp s) {
    time_t t = (time_t)s * 60;
    struct tm lt = *localtime(&t);
    return two(lt.tm_hour) + ":" + two(lt.tm_min);
}

// Stamp -> "DD-MM-YYYY HH:MM"
string formatDateTime(Stamp s) {
    time_t t = (time_t)s * 60;
    struct tm lt = *localtime(&t);
    return two(lt.tm_mday) + "-" + two(lt.tm_mon + 1) + "-" +
           toStr(lt.tm_year + 1900) + " " + formatTime(s);
}

// Minutes -> "2 hr 30 min"
string formatDuration(long minutes) {
    return toStr(minutes / 60) + " hr " + toStr(minutes % 60) + " min";
}

// Gets a time: from the computer clock (automatic) or from the user (manual)
// "reference" is only used in manual mode: if the typed time is earlier
// than the reference (entry time), it is taken as the NEXT day.
Stamp getTime(string label, Stamp reference) {
    if (autoTimeMode) {
        Stamp now = nowStamp();
        cout << label << " (from computer clock): "
             << formatDateTime(now) << "\n";
        return now;
    }
    cout << label << "\n";
    int h = readInt("   Hour   (0-23): ", 0, 23);
    int m = readInt("   Minute (0-59): ", 0, 59);
    Stamp typed = manualStamp(h * 60 + m);
    if (reference != 0 && typed < reference)
        typed += 24 * 60;           // next day
    return typed;
}

// Billed hours = every started hour counts, minimum 1 hour
int billedHours(long minutes) {
    long hours = (minutes + 59) / 60;
    if (hours < 1) hours = 1;
    return (int)hours;
}

/* ==========================================================
   PART 1 (Ali Raza): Abstract class Vehicle + derived classes
   ========================================================== */

// ---------- Abstract base class ----------
class Vehicle {
private:                       // Encapsulation: data is private
    string ownerName;
    string plateNumber;
    Stamp entryMinutes;        // entry time (minutes since 1970)
    int slotNumber;            // 1 .. MAX_SLOTS

public:
    Vehicle(string owner, string plate, Stamp entry, int slot) {
        ownerName = owner;
        plateNumber = plate;
        entryMinutes = entry;
        slotNumber = slot;
    }

    virtual ~Vehicle() {}      // virtual destructor (safe delete)

    // Public getters
    string getOwner() const { return ownerName; }
    string getPlate() const { return plateNumber; }
    Stamp getEntryMinutes() const { return entryMinutes; }
    int getSlot() const { return slotNumber; }

    // Pure virtual functions -> makes Vehicle ABSTRACT
    virtual double calculateFee(int hours) const = 0;
    virtual string getType() const = 0;
    virtual double getRate() const = 0;
};

// ---------- Car ----------
class Car : public Vehicle {
public:
    Car(string owner, string plate, Stamp entry, int slot)
        : Vehicle(owner, plate, entry, slot) {}

    double calculateFee(int hours) const { return hours * 50.0; }
    string getType() const { return "Car"; }
    double getRate() const { return 50.0; }
};

// ---------- Bike ----------
class Bike : public Vehicle {
public:
    Bike(string owner, string plate, Stamp entry, int slot)
        : Vehicle(owner, plate, entry, slot) {}

    double calculateFee(int hours) const { return hours * 20.0; }
    string getType() const { return "Bike"; }
    double getRate() const { return 20.0; }
};

// ---------- Truck ----------
class Truck : public Vehicle {
public:
    Truck(string owner, string plate, Stamp entry, int slot)
        : Vehicle(owner, plate, entry, slot) {}

    double calculateFee(int hours) const {
        return (hours * 100.0) + 100.0;   // extra fixed charge
    }
    string getType() const { return "Truck"; }
    double getRate() const { return 100.0; }
};

/* ==========================================================
   ParkingLot class: slots[0..19] = slot numbers 1..20
   A NULL slot means the slot is free.
   ========================================================== */
class ParkingLot {
private:
    Vehicle* slots[MAX_SLOTS];   // array of base-class pointers
    int count;                   // vehicles currently parked
    double totalEarnings;        // money collected today
    int totalExited;             // vehicles that have left
    int slipCounter;             // slip number for receipts

    // returns array index of vehicle with this plate, or -1
    int findByPlate(string plate) const {
        for (int i = 0; i < MAX_SLOTS; i++) {
            if (slots[i] != NULL && slots[i]->getPlate() == plate)
                return i;
        }
        return -1;
    }

    // returns index of first free slot, or -1 if full
    int firstFreeSlot() const {
        for (int i = 0; i < MAX_SLOTS; i++) {
            if (slots[i] == NULL) return i;
        }
        return -1;
    }

    // prints all details of a parked vehicle
    void printDetails(const Vehicle* v) const {
        cout << "  Slot Number   : " << v->getSlot() << "\n";
        cout << "  Owner Name    : " << v->getOwner() << "\n";
        cout << "  Vehicle Type  : " << v->getType() << "\n";
        cout << "  Plate Number  : " << v->getPlate() << "\n";
        cout << "  Entry Time    : " << formatDateTime(v->getEntryMinutes()) << "\n";
        cout << "  Rate per Hour : " << v->getRate() << " Rs\n";
    }

public:
    ParkingLot() {
        count = 0;
        totalEarnings = 0;
        totalExited = 0;
        slipCounter = 0;
        for (int i = 0; i < MAX_SLOTS; i++)
            slots[i] = NULL;
    }

    ~ParkingLot() {
        for (int i = 0; i < MAX_SLOTS; i++)
            delete slots[i];     // deleting NULL is safe
    }

    /* ------------------------------------------------------
       PART 2 (Sarbuland): Park a vehicle + View parked vehicles
       ------------------------------------------------------ */
    void parkVehicle() {
        cout << "\n----------- PARK A VEHICLE (ENTRY) -----------\n";

        int free = firstFreeSlot();
        if (free == -1) {
            cout << "  [!] Parking is FULL. No slot available.\n";
            return;
        }

        cout << "Select vehicle type:\n";
        cout << "  1. Car   (50 Rs/hour)\n";
        cout << "  2. Bike  (20 Rs/hour)\n";
        cout << "  3. Truck (100 Rs/hour + 100 Rs fixed)\n";
        int type = readInt("Enter choice (1-3): ", 1, 3);

        string owner = readText("Enter owner name: ");

        string plate;
        while (true) {
            plate = toUpper(readText("Enter plate number (e.g. LEA-1234): "));
            if (findByPlate(plate) != -1)
                cout << "  [!] This vehicle is already parked.\n";
            else
                break;
        }

        Stamp entry = getTime("ENTRY time", 0);

        int slotNo = free + 1;     // slot number shown to the user

        // Polymorphism: base pointer holds Car / Bike / Truck object
        Vehicle* v = NULL;
        if (type == 1)      v = new Car(owner, plate, entry, slotNo);
        else if (type == 2) v = new Bike(owner, plate, entry, slotNo);
        else                v = new Truck(owner, plate, entry, slotNo);

        slots[free] = v;
        count++;

        cout << "\n  ======== ENTRY CONFIRMED ========\n";
        printDetails(v);
        cout << "  =================================\n";
        cout << "  >>> Please park at SLOT NUMBER " << slotNo << " <<<\n";
        cout << "  Free slots remaining: " << (MAX_SLOTS - count) << "\n";
    }

    // Shows all parked vehicles with RUNNING parked time and bill so far
    void viewVehicles() const {
        cout << "\n----------- PARKED VEHICLES -----------\n";

        if (count == 0) {
            cout << "  No vehicle is parked right now.\n";
            return;
        }

        Stamp now = getTime("CURRENT time", 0);

        cout << "\n" << pad("Slot", 6) << pad("Owner", 14) << pad("Type", 7)
             << pad("Plate", 14) << pad("Entry", 18) << pad("Parked So Far", 16)
             << "Bill So Far\n";
        cout << "-----------------------------------------------------------------------------------\n";
        for (int i = 0; i < MAX_SLOTS; i++) {
            if (slots[i] == NULL) continue;
            const Vehicle* v = slots[i];

            Stamp current = now;
            if (!autoTimeMode && current < v->getEntryMinutes())
                current += 24 * 60;        // manual mode: next day

            long mins = current - v->getEntryMinutes();
            if (mins < 0) mins = 0;
            double bill = v->calculateFee(billedHours(mins));

            string owner = v->getOwner();
            if (owner.length() > 12) owner = owner.substr(0, 12);

            cout << pad(toStr(v->getSlot()), 6)
                 << pad(owner, 14)
                 << pad(v->getType(), 7)
                 << pad(v->getPlate(), 14)
                 << pad(formatDateTime(v->getEntryMinutes()), 18)
                 << pad(formatDuration(mins), 16)
                 << bill << " Rs\n";
        }
        cout << "-----------------------------------------------------------------------------------\n";
        cout << "Parked: " << count << "   Free: " << (MAX_SLOTS - count) << "\n";
    }

    // Shows which slots are free and which are occupied
    void showSlotMap() const {
        cout << "\n----------- SLOT MAP -----------\n";
        for (int i = 0; i < MAX_SLOTS; i++) {
            cout << "Slot " << (i + 1);
            if (i + 1 < 10) cout << " ";
            if (slots[i] == NULL)
                cout << " : FREE\n";
            else
                cout << " : OCCUPIED  (" << slots[i]->getPlate()
                     << " - " << slots[i]->getOwner() << ")\n";
        }
        cout << "Free: " << (MAX_SLOTS - count) << " / " << MAX_SLOTS << "\n";
    }

    /* ------------------------------------------------------
       PART 3 (Muhammad Ali): Exit a vehicle, time + fee + slip
       ------------------------------------------------------ */
    void exitVehicle() {
        cout << "\n----------- EXIT A VEHICLE -----------\n";

        if (count == 0) {
            cout << "  No vehicle is parked right now.\n";
            return;
        }

        string plate = toUpper(readText("Enter plate number of vehicle: "));

        int index = findByPlate(plate);
        if (index == -1) {
            cout << "  [!] Vehicle with plate " << plate << " not found.\n";
            return;
        }

        // Step 1: check full details of the vehicle first
        cout << "\n  --- Vehicle details (please verify) ---\n";
        printDetails(slots[index]);
        cout << "  ---------------------------------------\n";

        int confirm = readInt("Details correct? Continue exit? (1 = Yes, 0 = No): ", 0, 1);
        if (confirm == 0) {
            cout << "  Exit cancelled.\n";
            return;
        }

        // Step 2: exit time and calculations
        Stamp entryStamp = slots[index]->getEntryMinutes();
        Stamp exitStamp = getTime("EXIT time", entryStamp);

        long mins = exitStamp - entryStamp;
        if (mins < 0) mins = 0;
        int hours = billedHours(mins);

        // Polymorphism: correct calculateFee() is called automatically
        double fee = slots[index]->calculateFee(hours);

        slipCounter++;

        // Step 3: print the complete slip
        cout << "\n==================== PARKING SLIP ====================\n";
        cout << "  Slip No        : " << slipCounter << "\n";
        cout << "  Owner Name     : " << slots[index]->getOwner() << "\n";
        cout << "  Vehicle Type   : " << slots[index]->getType() << "\n";
        cout << "  Plate Number   : " << slots[index]->getPlate() << "\n";
        cout << "  Slot Number    : " << slots[index]->getSlot() << "\n";
        cout << "  ----------------------------------------------\n";
        cout << "  Entry Time     : " << formatDateTime(entryStamp) << "\n";
        cout << "  Exit Time      : " << formatDateTime(exitStamp) << "\n";
        cout << "  Total Parked   : " << formatDuration(mins) << "\n";
        cout << "  Billed Hours   : " << hours << "\n";
        cout << "  Rate per Hour  : " << slots[index]->getRate() << " Rs\n";
        if (slots[index]->getType() == "Truck")
            cout << "  Heavy Charge   : 100 Rs (fixed)\n";
        cout << "  ----------------------------------------------\n";
        cout << "  TOTAL BILL     : " << fee << " Rs\n";
        cout << "======================================================\n";
        cout << "        Thank you! Drive safely.\n";

        totalEarnings += fee;
        totalExited++;

        // Free the slot (no shifting needed, slot number stays fixed)
        delete slots[index];
        slots[index] = NULL;
        count--;

        cout << "\n  [OK] Slot " << (index + 1) << " is now free. Free slots: "
             << (MAX_SLOTS - count) << "\n";
    }

    // Extra feature: daily summary
    void showSummary() const {
        cout << "\n------------- TODAY'S SUMMARY -------------\n";
        cout << " Currently parked : " << count << "\n";
        cout << " Vehicles exited  : " << totalExited << "\n";
        cout << " Total earnings   : " << totalEarnings << " Rs\n";
        cout << "-------------------------------------------\n";
    }
};

/* ==========================================================
   PART 4 (Kashan): Menu interface
   ========================================================== */
void chooseTimeMode() {
    cout << "===========================================\n";
    cout << "     SMART PARKING FEE & TIME SIMULATOR\n";
    cout << "===========================================\n";
    cout << "Choose how time is taken:\n";
    cout << "  1. Automatic (computer clock)\n";
    cout << "  2. Manual    (type the time yourself)\n";
    int mode = readInt("Enter choice (1-2): ", 1, 2);
    autoTimeMode = (mode == 1);
    cout << "\nTime mode: " << (autoTimeMode ? "AUTOMATIC" : "MANUAL") << "\n";
}

void showMenu() {
    cout << "\n===========================================\n";
    cout << "     SMART PARKING FEE & TIME SIMULATOR\n";
    cout << "     Time mode: " << (autoTimeMode ? "Automatic" : "Manual") << "\n";
    cout << "===========================================\n";
    cout << "  1. Park a Vehicle (Entry)\n";
    cout << "  2. View Parked Vehicles (running time)\n";
    cout << "  3. Exit a Vehicle (Slip & Bill)\n";
    cout << "  4. Slot Map (free / occupied)\n";
    cout << "  5. Today's Summary\n";
    cout << "  6. Quit\n";
    cout << "===========================================\n";
}

int main() {
    ParkingLot lot;
    int choice;

    chooseTimeMode();

    do {
        showMenu();
        choice = readInt("Enter your choice (1-6): ", 1, 6);

        if (choice == 1)
            lot.parkVehicle();
        else if (choice == 2)
            lot.viewVehicles();
        else if (choice == 3)
            lot.exitVehicle();
        else if (choice == 4)
            lot.showSlotMap();
        else if (choice == 5)
            lot.showSummary();
        else
            cout << "\nThank you for using Smart Parking Simulator. Goodbye!\n";

    } while (choice != 6);

    return 0;
}
