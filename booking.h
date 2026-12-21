#pragma once
#include <ctime>
#include "structures.h"

const int FIRST_HOUR = 8;
const int LAST_HOUR = 22;
const int PEAK_HOUR = 17;
const int MAX_DAYS_AHEAD = 60;

tm* nowTime() {
    time_t now = time(0);
    return localtime(&now);
}

int todayKey() {
    tm* t = nowTime();
    return (t->tm_year + 1900) * 10000 + (t->tm_mon + 1) * 100 + t->tm_mday;
}

int currentHour() { return nowTime()->tm_hour; }

int daysInMonth(int month, int year) {
    int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    if (month == 2 && leap) return 29;
    return days[month - 1];
}

int nextDay(int key) {
    int year = key / 10000, month = key / 100 % 100, day = key % 100 + 1;
    if (day > daysInMonth(month, year)) {
        day = 1;
        month++;
    }
    if (month > 12) {
        month = 1;
        year++;
    }
    return year * 10000 + month * 100 + day;
}

bool parseDate(string text, int& key) {
    text = toLower(trim(text));
    if (text == "today") {
        key = todayKey();
        return true;
    }
    if (text == "tomorrow") {
        key = nextDay(todayKey());
        return true;
    }
    for (char& c : text)
        if (c == '/') c = '-';
    vector<string> parts = split(text, '-');
    if (parts.size() != 3) return false;
    for (string p : parts)
        if (!isNumber(p) || p.size() > 4) return false;
    int day = atoi(parts[0].c_str()), month = atoi(parts[1].c_str()), year = atoi(parts[2].c_str());
    if (year < 2000 || year > 2100 || month < 1 || month > 12 || day < 1 || day > daysInMonth(month, year)) return false;
    key = year * 10000 + month * 100 + day;
    return true;
}

string twoDigits(int n) { return (n < 10 ? "0" : "") + to_string(n); }

string dateText(int key) { return twoDigits(key % 100) + "-" + twoDigits(key / 100 % 100) + "-" + to_string(key / 10000); }

bool parseHour(string text, int& hour) {
    string clean = "";
    for (char c : toLower(text))
        if (c != ' ' && c != '.') clean += c;

    int i = 0;
    while (i < (int)clean.size() && isdigit((unsigned char)clean[i])) i++;
    if (i == 0 || i > 2) return false;

    int h = atoi(clean.substr(0, i).c_str());
    string rest = clean.substr(i);
    if (rest.substr(0, 3) == ":00") rest = rest.substr(3);

    if (rest == "pm" || rest == "am") {
        if (h < 1 || h > 12) return false;
        if (rest == "pm" && h < 12) h += 12;
        if (rest == "am" && h == 12) h = 0;
    } else if (rest == "") {
        if (h >= 1 && h <= 7) h += 12;
    } else {
        return false;
    }
    if (h > 23) return false;
    hour = h;
    return true;
}

string hourText(int hour) {
    int h = (hour % 12 == 0) ? 12 : hour % 12;
    return to_string(h) + (hour < 12 ? " AM" : " PM");
}

class Ground {
    int id, capacity;
    string name, sport;
    double offPeakRate, peakRate;

public:
    Ground(int i, string n, string s, double offPeak, double peak, int cap) {
        id = i;
        name = n;
        sport = s;
        offPeakRate = offPeak;
        peakRate = peak;
        capacity = cap;
    }
    int getId() { return id; }
    int getCapacity() { return capacity; }
    string getName() { return name; }
    string getSport() { return sport; }
    double getOffPeakRate() { return offPeakRate; }
    double getPeakRate() { return peakRate; }
    bool isPeak(int hour) { return hour >= PEAK_HOUR; }
    double rateForHour(int hour) { return isPeak(hour) ? peakRate : offPeakRate; }
};

class Booking {
    int id, groundId, date, hour, players;
    string name, phone, groundName;
    double total, perPlayer;
    bool active;

public:
    Booking(int i, string n, string p, int gId, string gName, int d, int h, int pl, double t, double per, bool a) {
        id = i;
        name = n;
        phone = p;
        groundId = gId;
        groundName = gName;
        date = d;
        hour = h;
        players = pl;
        total = t;
        perPlayer = per;
        active = a;
    }
    int getId() { return id; }
    int getGroundId() { return groundId; }
    int getDate() { return date; }
    int getHour() { return hour; }
    int getPlayers() { return players; }
    string getName() { return name; }
    string getPhone() { return phone; }
    string getGroundName() { return groundName; }
    double getTotal() { return total; }
    double getPerPlayer() { return perPlayer; }
    bool isActive() { return active; }
    void cancel() { active = false; }
};

long long makeKey(int date, int hour, int groundId) { return ((long long)date * 100 + hour) * 100 + groundId; }

class BookingManager {
    vector<Ground> grounds;
    vector<Booking> bookings;
    AVLTree slots;
    HashTable byPhone;
    string filePath;
    int nextId;

    bool canWrite() {
        ofstream test(filePath, ios::app);
        return test.good();
    }

    void save() {
        ofstream file(filePath);
        file << "ID,Name,Phone,GroundID,Ground,Date,Hour,Players,Total,PerPlayer,Status\n";
        for (Booking& b : bookings) {
            file << b.getId() << "," << b.getName() << "," << b.getPhone() << "," << b.getGroundId() << ","
                 << b.getGroundName() << "," << dateText(b.getDate()) << "," << b.getHour() << ","
                 << b.getPlayers() << "," << twoDecimals(b.getTotal()) << "," << twoDecimals(b.getPerPlayer())
                 << "," << (b.isActive() ? "ACTIVE" : "CANCELLED") << "\n";
        }
    }

public:
    BookingManager() { nextId = 1; }

    bool load(string folder) {
        vector<vector<string>> rows;
        if (!readTable(folder + "/grounds.txt", '|', 6, rows)) return false;
        for (vector<string> p : rows)
            grounds.push_back(Ground(atoi(p[0].c_str()), p[1], p[2], atof(p[3].c_str()), atof(p[4].c_str()), atoi(p[5].c_str())));

        filePath = folder + "/bookings.csv";
        if (!readTable(filePath, ',', 11, rows)) {
            save();
            return true;
        }
        for (vector<string> p : rows) {
            int date;
            if (!parseDate(p[5], date)) continue;
            int id = atoi(p[0].c_str()), groundId = atoi(p[3].c_str()), hour = atoi(p[6].c_str());
            bool active = (p[10] == "ACTIVE");
            bookings.push_back(Booking(id, p[1], p[2], groundId, p[4], date, hour, atoi(p[7].c_str()),
                                       atof(p[8].c_str()), atof(p[9].c_str()), active));
            int position = (int)bookings.size() - 1;
            byPhone.add(p[2], position);
            if (active) slots.insert(makeKey(date, hour, groundId), position);
            if (id >= nextId) nextId = id + 1;
        }
        return true;
    }

    vector<Ground>& getGrounds() { return grounds; }
    Booking& getBooking(int position) { return bookings[position]; }

    Ground* findGround(int id) {
        for (Ground& g : grounds)
            if (g.getId() == id) return &g;
        return nullptr;
    }

    int findBooking(int id) {
        for (int i = 0; i < (int)bookings.size(); i++)
            if (bookings[i].getId() == id) return i;
        return -1;
    }

    vector<int> bookingsOfPhone(string phone) {
        vector<int> result;
        LinkedList* list = byPhone.find(phone);
        if (list != nullptr)
            for (int i = 0; i < list->size(); i++) result.push_back(list->get(i));
        return result;
    }

    string cleanPhone(string text) {
        string digits = onlyDigits(text);
        if (digits.size() < 10 || digits.size() > 13) return "";
        return digits;
    }

    double splitCost(double total, int players) { return (int)(total / players * 100 + 0.5) / 100.0; }

    vector<int> freeHours(int groundId, int date) {
        bool taken[24] = {false};
        for (int position : slots.valuesBetween(makeKey(date, 0, 0), makeKey(date, 23, 99))) {
            Booking& b = bookings[position];
            if (b.getGroundId() == groundId) taken[b.getHour()] = true;
        }
        vector<int> result;
        for (int h = FIRST_HOUR; h <= LAST_HOUR; h++) {
            if (taken[h] || (date == todayKey() && h <= currentHour())) continue;
            result.push_back(h);
        }
        return result;
    }

    int createBooking(string name, string phone, int groundId, int date, int hour, int players, string& error) {
        Ground* g = findGround(groundId);
        if (g == nullptr || hour < FIRST_HOUR || hour > LAST_HOUR || players < 1 || players > g->getCapacity()) {
            error = "Invalid booking details.";
            return -1;
        }
        if (slots.exists(makeKey(date, hour, groundId))) {
            error = "That slot is already booked.";
            return -1;
        }
        if (!canWrite()) {
            error = "I cannot write bookings.csv. If it is open in Excel, close it and try again.";
            return -1;
        }
        double total = g->rateForHour(hour);
        bookings.push_back(Booking(nextId, name, phone, groundId, g->getName(), date, hour, players, total, splitCost(total, players), true));
        nextId++;
        int position = (int)bookings.size() - 1;
        slots.insert(makeKey(date, hour, groundId), position);
        byPhone.add(phone, position);
        save();
        return position;
    }

    bool cancelBooking(int id, string phone, string& error) {
        int position = findBooking(id);
        if (position == -1) error = "There is no booking with that ID.";
        else if (!bookings[position].isActive()) error = "That booking is already cancelled.";
        else if (bookings[position].getPhone() != cleanPhone(phone)) error = "That phone number does not match this booking.";
        else if (!canWrite()) error = "I cannot write bookings.csv. If it is open in Excel, close it and try again.";
        else {
            Booking& b = bookings[position];
            slots.remove(makeKey(b.getDate(), b.getHour(), b.getGroundId()));
            b.cancel();
            save();
            return true;
        }
        return false;
    }
};
