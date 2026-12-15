/*
    Airline Reservation System
    Programming Fundamentals Lab CS111l - 1st Semester

    Compile:
      g++ main.cpp -o airline_gui.exe -std=c++11 -mwindows -lgdi32 -luser32
    Run:
      .\airline_gui.exe
*/

#include <windows.h>
#include <fstream>
#include <sstream>
#include <string>
using namespace std;

// Program limits and file names
const int MAX_FLIGHTS = 20;
const int MAX_ROWS = 10;
const int MAX_COLS = 6;
const int MAX_RES = 200;
const int FIRST_ID = 1001;

const string FLIGHTS_FILE = "flights.txt";
const string SEATS_FILE = "seats.txt";
const string RESERVATIONS_FILE = "reservations.txt";
const string LOG_FILE = "log.txt";
const string NL = "\r\n";
const string APP_TITLE = "Airline Reservation System";

// Button and input box IDs
const int ID_BTN_FLIGHTS = 101;
const int ID_BTN_SEARCH_NO = 102;
const int ID_BTN_SEARCH_DEST = 103;
const int ID_BTN_SHOWMAP = 104;
const int ID_BTN_BOOK = 105;
const int ID_BTN_CANCEL = 106;
const int ID_BTN_RESERV = 107;
const int ID_BTN_TICKET = 108;
const int ID_BTN_STATS = 109;
const int ID_BTN_SORT_TIME = 110;
const int ID_BTN_SORT_FARE = 111;
const int ID_BTN_SORT_NAME = 112;
const int ID_BTN_SAVE_EXIT = 113;
const int ID_BTN_CLEAR = 114;

const int ID_EDIT_FLIGHT = 201;
const int ID_EDIT_SEAT = 202;
const int ID_EDIT_NAME = 203;
const int ID_EDIT_CNIC = 204;
const int ID_EDIT_PHONE = 205;
const int ID_EDIT_RESID = 206;

// Window and seat map sizes
const int WIN_W = 1100;
const int WIN_H = 640;
const int MAP_X = 470;
const int MAP_Y = 10;
const int MAP_W = 620;
const int MAP_H = 280;
const int GRID_X = MAP_X + 60;
const int GRID_Y = MAP_Y + 52;
const int CELL_W = 46;
const int CELL_H = 22;

// Data structures for flights and reservations
struct Flight {
    string flightNo;
    string destination;
    int hour;
    int minute;
    int fare;
    int rows;
    int cols;
    char seats[MAX_ROWS][MAX_COLS]; // 'O' = free, 'X' = booked
};

struct Reservation {
    string id;
    string flightNo;
    string name;
    string cnic;
    string phone;
    string seatNo;
    string status; // "Booked" or "Cancelled"
};

// Global program data and window controls
Flight flights[MAX_FLIGHTS];
int flightCount = 0;

Reservation reservations[MAX_RES];
int resCount = 0;
int nextId = FIRST_ID;
int shownFlight = -1;

HWND hMain, hFlightNo, hSeat, hName, hCnic, hPhone, hResId, hOutput;
HFONT uiFont, titleFont, monoFont;

// Simple string and validation helpers
string twoDigits(int n) {
    if (n < 10) return "0" + to_string(n);
    return to_string(n);
}

string toUpper(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] >= 'a' && s[i] <= 'z') {
            s[i] = s[i] - 'a' + 'A';
        }
    }
    return s;
}

string trim(string s) {
    int a = 0;
    int b = (int)s.length() - 1;
    while (a <= b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b >= a && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) b--;
    if (a > b) return "";
    return s.substr(a, b - a + 1);
}

string replaceChar(string s, char oldChar, char newChar) {
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] == oldChar) s[i] = newChar;
    }
    return s;
}

string pad(string s, int width) {
    while ((int)s.length() < width) s += " ";
    return s;
}

bool isDigits(string s) {
    if (s == "") return false;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return true;
}

bool isLetter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool isValidName(string name) {
    bool hasLetter = false;
    for (int i = 0; i < (int)name.length(); i++) {
        if (isLetter(name[i])) hasLetter = true;
        else if (name[i] != ' ') return false;
    }
    return hasLetter;
}

bool isValidCnic(string id) {
    if (isDigits(id)) return (int)id.length() == 13;
    if ((int)id.length() < 6 || (int)id.length() > 15) return false;
    for (int i = 0; i < (int)id.length(); i++) {
        bool ok = isLetter(id[i]) || (id[i] >= '0' && id[i] <= '9');
        if (!ok) return false;
    }
    return true;
}

bool isValidPhone(string phone) {
    return isDigits(phone) && (int)phone.length() == 11;
}

bool parseTime(string text, int& hour, int& minute) {
    if ((int)text.length() != 5 || text[2] != ':') return false;
    string hh = text.substr(0, 2);
    string mm = text.substr(3, 2);
    if (!isDigits(hh) || !isDigits(mm)) return false;

    int h = stoi(hh);
    int m = stoi(mm);
    if (h > 23 || m > 59) return false;

    hour = h;
    minute = m;
    return true;
}

string timeToString(Flight f) {
    return twoDigits(f.hour) + ":" + twoDigits(f.minute);
}

string makeSeatName(int row, int col) {
    return to_string(row + 1) + (char)('A' + col);
}

// Search and seat helpers

int findFlight(string flightNo) {
    flightNo = toUpper(flightNo);
    for (int i = 0; i < flightCount; i++) {
        if (toUpper(flights[i].flightNo) == flightNo) return i;
    }
    return -1;
}

int findReservation(string id) {
    id = toUpper(id);
    for (int i = 0; i < resCount; i++) {
        if (toUpper(reservations[i].id) == id) return i;
    }
    return -1;
}

bool parseSeat(string seat, int fIndex, int& row, int& col) {
    seat = toUpper(trim(seat));
    int len = (int)seat.length();
    if (len < 2 || len > 3) return false;

    char letter = seat[len - 1];
    string rowText = seat.substr(0, len - 1);
    if (!isDigits(rowText)) return false;

    int rowNum = stoi(rowText);
    if (rowNum < 1 || rowNum > flights[fIndex].rows) return false;
    if (letter < 'A' || letter >= 'A' + flights[fIndex].cols) return false;

    row = rowNum - 1;
    col = letter - 'A';
    return true;
}

int countFreeSeats(Flight& f) {
    int count = 0;
    for (int r = 0; r < f.rows; r++) {
        for (int c = 0; c < f.cols; c++) {
            if (f.seats[r][c] == 'O') count++;
        }
    }
    return count;
}

// File loading, saving, and logging (empty return string means no error)

string loadFlights() {
    ifstream in(FLIGHTS_FILE.c_str());
    if (!in) {
        return "Cannot open " + FLIGHTS_FILE + ".\nPut the file in the same folder as the program.";
    }

    int n = 0;
    if (!(in >> n)) return FLIGHTS_FILE + ": the first line must be the number of flights.";
    if (n < 1 || n > MAX_FLIGHTS) {
        return FLIGHTS_FILE + ": number of flights must be from 1 to " + to_string(MAX_FLIGHTS) + ".";
    }

    for (int i = 0; i < n; i++) {
        string dest, timeText;
        string which = "flight " + to_string(i + 1);
        Flight& f = flights[i];

        if (!(in >> f.flightNo >> dest >> timeText >> f.fare >> f.rows >> f.cols)) {
            return FLIGHTS_FILE + ": " + which + " is missing data.";
        }
        if (!parseTime(timeText, f.hour, f.minute)) {
            return FLIGHTS_FILE + ": " + which + " has a bad time. Use HH:MM.";
        }
        if (f.fare <= 0) return FLIGHTS_FILE + ": " + which + " has a bad fare.";
        if (f.rows < 1 || f.rows > MAX_ROWS || f.cols < 1 || f.cols > MAX_COLS) {
            return FLIGHTS_FILE + ": " + which + " has bad rows or columns.";
        }

        for (int j = 0; j < i; j++) {
            if (toUpper(flights[j].flightNo) == toUpper(f.flightNo)) {
                return FLIGHTS_FILE + ": flight number " + f.flightNo + " is repeated.";
            }
        }

        f.destination = replaceChar(dest, '_', ' ');
        for (int r = 0; r < MAX_ROWS; r++) {
            for (int c = 0; c < MAX_COLS; c++) {
                f.seats[r][c] = 'O';
            }
        }
    }

    flightCount = n;
    return "";
}

string loadSeats() {
    ifstream in(SEATS_FILE.c_str());
    if (!in) return "";

    string flightNo;
    while (in >> flightNo) {
        int fIndex = findFlight(flightNo);
        if (fIndex == -1) return SEATS_FILE + ": unknown flight " + flightNo + ".";

        Flight& f = flights[fIndex];
        for (int r = 0; r < f.rows; r++) {
            string rowText;
            if (!(in >> rowText)) return SEATS_FILE + ": flight " + flightNo + " is missing a seat row.";
            if ((int)rowText.length() != f.cols) {
                return SEATS_FILE + ": flight " + flightNo + " row " + to_string(r + 1) +
                       " must have " + to_string(f.cols) + " seats.";
            }
            for (int c = 0; c < f.cols; c++) {
                if (rowText[c] != 'O' && rowText[c] != 'X') {
                    return SEATS_FILE + ": flight " + flightNo + " has a seat that is not O or X.";
                }
                f.seats[r][c] = rowText[c];
            }
        }
    }
    return "";
}

string loadReservations() {
    resCount = 0;
    nextId = FIRST_ID;

    ifstream in(RESERVATIONS_FILE.c_str());
    if (!in) return "";

    string line;
    int lineNo = 0;
    int highest = FIRST_ID - 1;

    while (getline(in, line)) {
        lineNo++;
        line = trim(line);
        if (line == "") continue;
        if (resCount >= MAX_RES) {
            return RESERVATIONS_FILE + ": more than " + to_string(MAX_RES) + " reservations.";
        }

        istringstream ss(line);
        Reservation r;
        string extra;
        if (!(ss >> r.id >> r.flightNo >> r.name >> r.cnic >> r.phone >> r.seatNo >> r.status) ||
            (ss >> extra)) {
            return RESERVATIONS_FILE + " line " + to_string(lineNo) + " is not in the right form.";
        }

        if ((int)r.id.length() < 2 || (int)r.id.length() > 9 || r.id[0] != 'R' || !isDigits(r.id.substr(1))) {
            return RESERVATIONS_FILE + " line " + to_string(lineNo) + ": bad id " + r.id + ".";
        }
        if (findReservation(r.id) != -1) {
            return RESERVATIONS_FILE + " line " + to_string(lineNo) + ": id " + r.id + " is repeated.";
        }
        if (r.status != "Booked" && r.status != "Cancelled") {
            return RESERVATIONS_FILE + " line " + to_string(lineNo) + ": status must be Booked or Cancelled.";
        }

        r.name = replaceChar(r.name, '_', ' ');
        reservations[resCount] = r;
        resCount++;

        int num = stoi(r.id.substr(1));
        if (num > highest) highest = num;
    }

    nextId = highest + 1;
    return "";
}

string checkSeatsMatch() {
    for (int i = 0; i < resCount; i++) {
        int fIndex = findFlight(reservations[i].flightNo);
        if (fIndex == -1) {
            return "Reservation " + reservations[i].id + " uses unknown flight " + reservations[i].flightNo + ".";
        }

        int row = 0, col = 0;
        if (!parseSeat(reservations[i].seatNo, fIndex, row, col)) {
            return "Reservation " + reservations[i].id + " has a bad seat " + reservations[i].seatNo + ".";
        }
        if (reservations[i].status == "Booked" && flights[fIndex].seats[row][col] != 'X') {
            return "Reservation " + reservations[i].id + " is Booked, but seat " +
                   reservations[i].seatNo + " is free in the seat file.";
        }
    }

    for (int f = 0; f < flightCount; f++) {
        int bookedOnMap = 0;
        for (int r = 0; r < flights[f].rows; r++) {
            for (int c = 0; c < flights[f].cols; c++) {
                if (flights[f].seats[r][c] == 'X') bookedOnMap++;
            }
        }

        int bookedInList = 0;
        for (int i = 0; i < resCount; i++) {
            if (reservations[i].status == "Booked" && findFlight(reservations[i].flightNo) == f) {
                bookedInList++;
            }
        }

        if (bookedOnMap != bookedInList) {
            return "Flight " + flights[f].flightNo + ": the seat map has " +
                   to_string(bookedOnMap) + " booked seats, but the list has " +
                   to_string(bookedInList) + ".";
        }
    }
    return "";
}

string saveFiles() {
    ofstream seatOut(SEATS_FILE.c_str());
    if (!seatOut) return "Cannot write to " + SEATS_FILE + ".";
    for (int i = 0; i < flightCount; i++) {
        seatOut << flights[i].flightNo << "\n";
        for (int r = 0; r < flights[i].rows; r++) {
            for (int c = 0; c < flights[i].cols; c++) {
                seatOut << flights[i].seats[r][c];
            }
            seatOut << "\n";
        }
    }
    if (!seatOut) return "Could not finish writing " + SEATS_FILE + ".";

    ofstream resOut(RESERVATIONS_FILE.c_str());
    if (!resOut) return "Cannot write to " + RESERVATIONS_FILE + ".";
    for (int i = 0; i < resCount; i++) {
        resOut << reservations[i].id << " "
               << reservations[i].flightNo << " "
               << replaceChar(reservations[i].name, ' ', '_') << " "
               << reservations[i].cnic << " "
               << reservations[i].phone << " "
               << reservations[i].seatNo << " "
               << reservations[i].status << "\n";
    }
    if (!resOut) return "Could not finish writing " + RESERVATIONS_FILE + ".";

    return "";
}

void writeLog(string message) {
    ofstream out(LOG_FILE.c_str(), ios::app);
    if (out) out << message << "\n";
}

// Text formatting and sorting
string flightsTable(Flight list[], int count) {
    string out = "FLIGHT LIST" + NL + NL;
    out += pad("Flight", 10) + pad("Destination", 14) + pad("Time", 8) + pad("Fare", 10) + "Free/Total" + NL;
    out += "---------------------------------------------------" + NL;

    for (int i = 0; i < count; i++) {
        int total = list[i].rows * list[i].cols;
        out += pad(list[i].flightNo, 10) + pad(list[i].destination, 14) +
               pad(timeToString(list[i]), 8) + pad(to_string(list[i].fare), 10) +
               to_string(countFreeSeats(list[i])) + "/" + to_string(total) + NL;
    }
    return out;
}

string flightDetailsText(int fIndex) {
    Flight& f = flights[fIndex];
    int total = f.rows * f.cols;
    string out = "--------------------------------" + NL;
    out += "Flight Number : " + f.flightNo + NL;
    out += "Destination   : " + f.destination + NL;
    out += "Departure     : " + timeToString(f) + NL;
    out += "Fare          : Rs. " + to_string(f.fare) + NL;
    out += "Seats         : " + to_string(countFreeSeats(f)) + " free out of " + to_string(total) + NL;
    out += "--------------------------------" + NL;
    return out;
}

string ticketText(Reservation r, Flight f) {
    string out = "==============================" + NL;
    out += "         AIRLINE TICKET" + NL;
    out += "==============================" + NL;
    out += "Reservation ID : " + r.id + NL;
    out += "Status         : " + r.status + NL;
    out += "Passenger      : " + r.name + NL;
    out += "CNIC/Passport  : " + r.cnic + NL;
    out += "Phone          : " + r.phone + NL;
    out += "Flight         : " + f.flightNo + NL;
    out += "Destination    : " + f.destination + NL;
    out += "Departure      : " + timeToString(f) + NL;
    out += "Seat           : " + r.seatNo + NL;
    out += "Fare           : Rs. " + to_string(f.fare) + NL;
    out += "==============================" + NL;
    return out;
}

string reservationsTable(Reservation list[], int count) {
    int booked = 0, cancelled = 0;
    string out = "ALL RESERVATIONS" + NL + NL;
    out += pad("ID", 8) + pad("Flight", 8) + pad("Seat", 6) + pad("Name", 20) +
           pad("CNIC/Passport", 16) + pad("Phone", 14) + "Status" + NL;
    out += "---------------------------------------------------------------------------" + NL;

    for (int i = 0; i < count; i++) {
        string shortName = list[i].name;
        if ((int)shortName.length() > 18) shortName = shortName.substr(0, 18);

        out += pad(list[i].id, 8) + pad(list[i].flightNo, 8) + pad(list[i].seatNo, 6) +
               pad(shortName, 20) + pad(list[i].cnic, 16) + pad(list[i].phone, 14) +
               list[i].status + NL;

        if (list[i].status == "Booked") booked++;
        else cancelled++;
    }

    out += "---------------------------------------------------------------------------" + NL;
    out += "Booked: " + to_string(booked) + "   Cancelled: " + to_string(cancelled) + NL;
    return out;
}

string statisticsText() {
    int bookings[MAX_FLIGHTS] = {0};
    int income[MAX_FLIGHTS] = {0};
    int totalBookings = 0, totalIncome = 0;

    for (int i = 0; i < resCount; i++) {
        if (reservations[i].status == "Booked") {
            int fIndex = findFlight(reservations[i].flightNo);
            if (fIndex != -1) {
                bookings[fIndex]++;
                income[fIndex] += flights[fIndex].fare;
                totalBookings++;
                totalIncome += flights[fIndex].fare;
            }
        }
    }

    string out = "========== STATISTICS ==========" + NL + NL;
    out += "Bookings per flight:" + NL;
    for (int i = 0; i < flightCount; i++) {
        out += pad(flights[i].flightNo, 8) + pad(flights[i].destination, 14) + "| ";
        for (int s = 0; s < bookings[i]; s++) out += "*";
        out += " " + to_string(bookings[i]) + NL;
    }

    out += NL + "Income per flight (Booked only):" + NL;
    for (int i = 0; i < flightCount; i++) {
        out += pad(flights[i].flightNo, 8) + pad(flights[i].destination, 14) +
               "Rs. " + to_string(income[i]) + NL;
    }

    out += NL + "Total bookings: " + to_string(totalBookings) + NL;
    out += "Total income  : Rs. " + to_string(totalIncome) + NL;

    int best = 0, bestTotal = 0;
    for (int i = 0; i < flightCount; i++) {
        int cityTotal = 0;
        for (int j = 0; j < flightCount; j++) {
            if (toUpper(flights[i].destination) == toUpper(flights[j].destination)) {
                cityTotal += bookings[j];
            }
        }
        if (i == 0 || cityTotal > bestTotal) {
            best = i;
            bestTotal = cityTotal;
        }
    }

    if (totalBookings == 0) out += "Most popular destination: none yet" + NL;
    else out += "Most popular destination: " + flights[best].destination +
                " (" + to_string(bestTotal) + " bookings)" + NL;
    return out;
}

void sortFlights(Flight list[], int count, bool byTime) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            int a = byTime ? (list[j].hour * 60 + list[j].minute) : list[j].fare;
            int b = byTime ? (list[j + 1].hour * 60 + list[j + 1].minute) : list[j + 1].fare;
            if (a > b) {
                Flight temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
        }
    }
}

void sortReservations(Reservation list[], int count) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            if (toUpper(list[j].name) > toUpper(list[j + 1].name)) {
                Reservation temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
        }
    }
}

// GUI helpers and seat map drawing
string getText(HWND box) {
    char buffer[256];
    GetWindowTextA(box, buffer, 256);
    return trim(string(buffer));
}

void showOutput(string text) {
    SetWindowTextA(hOutput, text.c_str());
}

void showWarning(string message) {
    MessageBoxA(hMain, message.c_str(), APP_TITLE.c_str(), MB_OK | MB_ICONWARNING);
}

void repaintSeatMap() {
    RECT area = {MAP_X, MAP_Y, MAP_X + MAP_W, MAP_Y + MAP_H};
    InvalidateRect(hMain, &area, FALSE);
}

bool seatAtPoint(int x, int y, int& row, int& col) {
    if (shownFlight < 0) return false;

    x -= GRID_X;
    y -= GRID_Y;
    if (x < 0 || y < 0) return false;

    int c = x / CELL_W;
    int r = y / CELL_H;
    if (r >= flights[shownFlight].rows || c >= flights[shownFlight].cols) return false;
    if (x % CELL_W >= CELL_W - 6 || y % CELL_H >= CELL_H - 3) return false;

    row = r;
    col = c;
    return true;
}

void paintSeatMap(HDC dc) {
    RECT area = {MAP_X, MAP_Y, MAP_X + MAP_W, MAP_Y + MAP_H};

    HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
    HBRUSH green = CreateSolidBrush(RGB(46, 160, 67));
    HBRUSH red = CreateSolidBrush(RGB(200, 50, 50));
    HBRUSH blue = CreateSolidBrush(RGB(30, 90, 200));
    HBRUSH border = CreateSolidBrush(RGB(120, 120, 120));

    FillRect(dc, &area, white);
    FrameRect(dc, &area, border);
    SetBkMode(dc, TRANSPARENT);
    HFONT oldFont = (HFONT)SelectObject(dc, uiFont);
    SetTextColor(dc, RGB(0, 0, 0));

    if (shownFlight < 0) {
        string msg = "SEAT MAP: type a flight number, then click Show Seat Map.";
        TextOutA(dc, MAP_X + 15, MAP_Y + 15, msg.c_str(), (int)msg.length());
    } else {
        Flight& f = flights[shownFlight];
        string title = "Flight " + f.flightNo + " to " + f.destination +
                       "   |   " + timeToString(f) +
                       "   |   Rs. " + to_string(f.fare) +
                       "   |   Free seats: " + to_string(countFreeSeats(f)) +
                       "/" + to_string(f.rows * f.cols);
        TextOutA(dc, MAP_X + 15, MAP_Y + 10, title.c_str(), (int)title.length());

        int selRow = -1, selCol = -1;
        parseSeat(getText(hSeat), shownFlight, selRow, selCol);

        for (int c = 0; c < f.cols; c++) {
            char letter = 'A' + c;
            TextOutA(dc, GRID_X + c * CELL_W + 16, GRID_Y - 22, &letter, 1);
        }

        for (int r = 0; r < f.rows; r++) {
            SetTextColor(dc, RGB(0, 0, 0));
            string rowNum = to_string(r + 1);
            TextOutA(dc, MAP_X + 25, GRID_Y + r * CELL_H + 3, rowNum.c_str(), (int)rowNum.length());

            SetTextColor(dc, RGB(255, 255, 255));
            for (int c = 0; c < f.cols; c++) {
                RECT cell = {
                    GRID_X + c * CELL_W,
                    GRID_Y + r * CELL_H,
                    GRID_X + c * CELL_W + CELL_W - 6,
                    GRID_Y + r * CELL_H + CELL_H - 3
                };

                HBRUSH brush = green;
                if (f.seats[r][c] == 'X') brush = red;
                else if (r == selRow && c == selCol) brush = blue;

                FillRect(dc, &cell, brush);
                string label = makeSeatName(r, c);
                DrawTextA(dc, label.c_str(), -1, &cell, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
        }

        SetTextColor(dc, RGB(0, 0, 0));
        int legendX = GRID_X + MAX_COLS * CELL_W + 30;
        HBRUSH brushes[3] = {green, red, blue};
        const char* names[3] = {"Available", "Booked", "Your choice"};
        for (int i = 0; i < 3; i++) {
            RECT box = {legendX, GRID_Y + i * 30, legendX + 22, GRID_Y + i * 30 + 16};
            FillRect(dc, &box, brushes[i]);
            TextOutA(dc, legendX + 32, GRID_Y + i * 30, names[i], lstrlenA(names[i]));
        }
        TextOutA(dc, legendX, GRID_Y + 100, "Click a green seat", 18);
        TextOutA(dc, legendX, GRID_Y + 118, "to choose it.", 13);
    }

    SelectObject(dc, oldFont);
    DeleteObject(white);
    DeleteObject(green);
    DeleteObject(red);
    DeleteObject(blue);
    DeleteObject(border);
}

HFONT makeFont(int size, bool bold, const char* name) {
    int weight = bold ? FW_BOLD : FW_NORMAL;
    DWORD pitch = (string(name) == "Courier New") ? (FIXED_PITCH | FF_MODERN) : (DEFAULT_PITCH | FF_SWISS);
    return CreateFontA(size, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, pitch, name);
}

HWND makeControl(HWND parent, const char* kind, const char* text, DWORD style, DWORD extraStyle,
                 int x, int y, int w, int h, int id, HFONT font) {
    HWND ctrl = CreateWindowExA(extraStyle, kind, text, style | WS_CHILD | WS_VISIBLE,
                                x, y, w, h, parent, (HMENU)(size_t)id, GetModuleHandleA(NULL), NULL);
    SendMessageA(ctrl, WM_SETFONT, (WPARAM)font, TRUE);
    return ctrl;
}

HWND addInput(HWND parent, const char* label, int y, int id, int limit) {
    makeControl(parent, "STATIC", label, SS_LEFT, 0, 220, y, 235, 18, 0, uiFont);
    HWND box = makeControl(parent, "EDIT", "", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE,
                           220, y + 20, 235, 26, id, uiFont);
    SendMessageA(box, EM_SETLIMITTEXT, limit, 0);
    return box;
}

void createControls(HWND parent) {
    uiFont = makeFont(-14, false, "Segoe UI");
    titleFont = makeFont(-22, true, "Segoe UI");
    monoFont = makeFont(-13, false, "Courier New");

    makeControl(parent, "STATIC", "AIRLINE RESERVATION", SS_LEFT, 0, 10, 10, 440, 30, 0, titleFont);

    const char* buttonText[13] = {
        "Display All Flights", "Search by Flight No.", "Search by Destination",
        "Show Seat Map", "Book a Ticket", "Cancel a Reservation",
        "View All Reservations", "View Passenger Ticket", "Statistics",
        "Flights by Time", "Flights by Fare", "Reservations by Name",
        "Save and Exit"
    };
    int buttonId[13] = {
        ID_BTN_FLIGHTS, ID_BTN_SEARCH_NO, ID_BTN_SEARCH_DEST,
        ID_BTN_SHOWMAP, ID_BTN_BOOK, ID_BTN_CANCEL,
        ID_BTN_RESERV, ID_BTN_TICKET, ID_BTN_STATS,
        ID_BTN_SORT_TIME, ID_BTN_SORT_FARE, ID_BTN_SORT_NAME,
        ID_BTN_SAVE_EXIT
    };

    for (int i = 0; i < 13; i++) {
        makeControl(parent, "BUTTON", buttonText[i], BS_PUSHBUTTON | WS_TABSTOP, 0,
                    10, 50 + i * 40, 190, 34, buttonId[i], uiFont);
    }

    hFlightNo = addInput(parent, "Flight No. / Destination:", 50, ID_EDIT_FLIGHT, 20);
    hSeat = addInput(parent, "Seat (example 3B), or click the map:", 108, ID_EDIT_SEAT, 3);
    hName = addInput(parent, "Passenger Full Name:", 166, ID_EDIT_NAME, 30);
    hCnic = addInput(parent, "CNIC (13 digits) / Passport:", 224, ID_EDIT_CNIC, 15);
    hPhone = addInput(parent, "Phone (11 digits):", 282, ID_EDIT_PHONE, 11);
    hResId = addInput(parent, "Reservation ID (example R1001):", 340, ID_EDIT_RESID, 9);

    makeControl(parent, "BUTTON", "Clear Fields", BS_PUSHBUTTON | WS_TABSTOP, 0,
                220, 405, 235, 34, ID_BTN_CLEAR, uiFont);

    makeControl(parent, "STATIC",
                "How to book:\n1. Type the flight number and click Show Seat Map.\n"
                "2. Click a green seat.\n3. Fill in the passenger details.\n"
                "4. Click Book a Ticket.\n\nTo cancel or view a ticket, type the Reservation ID.",
                SS_LEFT, 0, 220, 455, 235, 160, 0, uiFont);

    hOutput = makeControl(parent, "EDIT", "",
                          ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL | WS_VSCROLL | WS_HSCROLL,
                          WS_EX_CLIENTEDGE, MAP_X, 300, MAP_W, 330, 0, monoFont);
    SendMessageA(hOutput, EM_SETLIMITTEXT, 1000000, 0);

    showOutput("Welcome to the Airline Reservation System." + NL + NL +
               to_string(flightCount) + " flights and " + to_string(resCount) +
               " reservations were loaded." + NL + NL +
               "Use the buttons on the left. They are the program menu.");
}

// Button actions
void onSearchNumber() {
    string flightNo = getText(hFlightNo);
    if (flightNo == "") {
        showWarning("Please type a flight number in the first box.");
        return;
    }

    int index = findFlight(flightNo);
    if (index == -1) {
        showOutput("No flight found with number " + flightNo + ".");
        return;
    }

    shownFlight = index;
    repaintSeatMap();
    showOutput("SEARCH RESULT" + NL + NL + flightDetailsText(index));
}

void onSearchDestination() {
    string key = getText(hFlightNo);
    if (key == "") {
        showWarning("Please type a city in the first box.");
        return;
    }

    string result = "SEARCH RESULT" + NL + NL;
    int found = 0;
    for (int i = 0; i < flightCount; i++) {
        if (toUpper(flights[i].destination).find(toUpper(key)) != string::npos) {
            result += flightDetailsText(i) + NL;
            found++;
        }
    }

    if (found == 0) result = "No flights found for destination: " + key;
    showOutput(result);
}

int requireFlight() {
    string flightNo = getText(hFlightNo);
    if (flightNo == "") {
        showWarning("Please type a flight number in the first box.");
        return -1;
    }
    int index = findFlight(flightNo);
    if (index == -1) {
        showWarning("No flight found with number " + flightNo + ".");
        return -1;
    }
    return index;
}

int requireReservation() {
    string id = getText(hResId);
    if (id == "") {
        showWarning("Please type the reservation id, like R1001, in the last box.");
        return -1;
    }
    int index = findReservation(id);
    if (index == -1) {
        showWarning("No reservation found with id " + id + ".");
        return -1;
    }
    return index;
}

void onShowSeatMap() {
    int index = requireFlight();
    if (index == -1) return;

    shownFlight = index;
    repaintSeatMap();
    showOutput(flightDetailsText(index));
}

void onBook() {
    int index = requireFlight();
    if (index == -1) return;
    if (resCount >= MAX_RES) {
        showWarning("The reservation list is full.");
        return;
    }

    Flight& f = flights[index];
    shownFlight = index;
    repaintSeatMap();

    if (countFreeSeats(f) == 0) {
        showWarning("Sorry, flight " + f.flightNo + " is full.");
        return;
    }

    int row = 0, col = 0;
    if (!parseSeat(getText(hSeat), index, row, col)) {
        string lastLetter(1, (char)('A' + f.cols - 1));
        showWarning("Seat is not valid.\nUse a row and a letter, like 3B.\nRows 1 to " +
                    to_string(f.rows) + ", letters A to " + lastLetter + ".");
        SetFocus(hSeat);
        return;
    }
    if (f.seats[row][col] == 'X') {
        showWarning("Seat " + makeSeatName(row, col) + " is already booked.");
        SetFocus(hSeat);
        return;
    }

    string name = getText(hName);
    if (!isValidName(name)) {
        showWarning("Please type the passenger name using letters and spaces only.");
        SetFocus(hName);
        return;
    }

    string cnic = toUpper(getText(hCnic));
    if (!isValidCnic(cnic)) {
        showWarning("CNIC must be 13 digits.\nA passport must be 6 to 15 letters or digits.");
        SetFocus(hCnic);
        return;
    }

    string phone = getText(hPhone);
    if (!isValidPhone(phone)) {
        showWarning("Phone must be 11 digits, like 03001234567.");
        SetFocus(hPhone);
        return;
    }

    string question = "Book seat " + makeSeatName(row, col) + " on flight " + f.flightNo +
                      " to " + f.destination + "?\n\nPassenger: " + name +
                      "\nFare: Rs. " + to_string(f.fare);
    if (MessageBoxA(hMain, question.c_str(), "Confirm Booking", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        showOutput("Booking was not confirmed. The seat is still free.");
        return;
    }

    Reservation& r = reservations[resCount];
    r.id = "R" + to_string(nextId++);
    r.flightNo = f.flightNo;
    r.name = name;
    r.cnic = cnic;
    r.phone = phone;
    r.seatNo = makeSeatName(row, col);
    r.status = "Booked";
    f.seats[row][col] = 'X';
    resCount++;
    writeLog("Booking " + r.id + " confirmed.");

    showOutput("BOOKING CONFIRMED!" + NL + NL + ticketText(r, f));
    repaintSeatMap();

    string err = saveFiles();
    if (err != "") {
        showWarning("The booking was made, but it could not be saved yet.\n" + err +
                    "\nClick Save and Exit to try again.");
    }

    SetWindowTextA(hSeat, "");
    SetWindowTextA(hName, "");
    SetWindowTextA(hCnic, "");
    SetWindowTextA(hPhone, "");
}

void onCancel() {
    int index = requireReservation();
    if (index == -1) return;
    if (reservations[index].status == "Cancelled") {
        showWarning("Reservation " + reservations[index].id + " is already cancelled.");
        return;
    }

    int fIndex = findFlight(reservations[index].flightNo);
    int row = 0, col = 0;
    if (fIndex == -1 || !parseSeat(reservations[index].seatNo, fIndex, row, col)) {
        showWarning("This reservation has a flight or seat that is not valid.");
        return;
    }

    string question = "Cancel reservation " + reservations[index].id + " (" +
                      reservations[index].name + ", flight " + reservations[index].flightNo +
                      ", seat " + reservations[index].seatNo + ")?";
    if (MessageBoxA(hMain, question.c_str(), "Confirm Cancellation", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        showOutput("Cancellation stopped. Nothing was changed.");
        return;
    }

    reservations[index].status = "Cancelled";
    flights[fIndex].seats[row][col] = 'O';
    writeLog("Reservation " + reservations[index].id + " cancelled.");

    shownFlight = fIndex;
    repaintSeatMap();

    showOutput("RESERVATION CANCELLED" + NL + NL +
               ticketText(reservations[index], flights[fIndex]) + NL +
               "Seat " + reservations[index].seatNo + " on flight " +
               flights[fIndex].flightNo + " is free again.");

    string err = saveFiles();
    if (err != "") {
        showWarning("The change was made, but it could not be saved yet.\n" + err +
                    "\nClick Save and Exit to try again.");
    }
}

void onViewTicket() {
    int index = requireReservation();
    if (index == -1) return;

    int fIndex = findFlight(reservations[index].flightNo);
    if (fIndex == -1) {
        showWarning("The flight for this reservation was not found.");
        return;
    }

    showOutput(ticketText(reservations[index], flights[fIndex]));
}

void onSortFlights(bool byTime) {
    Flight temp[MAX_FLIGHTS];
    for (int i = 0; i < flightCount; i++) temp[i] = flights[i];
    sortFlights(temp, flightCount, byTime);

    string heading = byTime ? "(sorted by departure time)" : "(sorted by fare)";
    showOutput(flightsTable(temp, flightCount) + NL + heading);
}

void onSortReservations() {
    if (resCount == 0) {
        showOutput("There are no reservations yet.");
        return;
    }

    Reservation temp[MAX_RES];
    for (int i = 0; i < resCount; i++) temp[i] = reservations[i];
    sortReservations(temp, resCount);
    showOutput(reservationsTable(temp, resCount) + NL + "(sorted by passenger name)");
}

void onClearFields() {
    SetWindowTextA(hFlightNo, "");
    SetWindowTextA(hSeat, "");
    SetWindowTextA(hName, "");
    SetWindowTextA(hCnic, "");
    SetWindowTextA(hPhone, "");
    SetWindowTextA(hResId, "");
    SetFocus(hFlightNo);
}

bool saveEverything() {
    string err = saveFiles();
    if (err != "") {
        MessageBoxA(hMain, ("Data could not be saved:\n" + err).c_str(), APP_TITLE.c_str(), MB_OK | MB_ICONERROR);
        return false;
    }
    writeLog("Data saved. Program closed.");
    return true;
}

// Main window event handler and entry point
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            hMain = hwnd;
            createControls(hwnd);
            return 0;

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);

            if (id == ID_EDIT_SEAT && code == EN_CHANGE) {
                repaintSeatMap();
                return 0;
            }
            if (code != BN_CLICKED) break;

            switch (id) {
                case ID_BTN_FLIGHTS:     showOutput(flightsTable(flights, flightCount)); break;
                case ID_BTN_SEARCH_NO:   onSearchNumber(); break;
                case ID_BTN_SEARCH_DEST: onSearchDestination(); break;
                case ID_BTN_SHOWMAP:     onShowSeatMap(); break;
                case ID_BTN_BOOK:        onBook(); break;
                case ID_BTN_CANCEL:      onCancel(); break;
                case ID_BTN_RESERV:
                    showOutput(resCount == 0 ? "There are no reservations yet."
                                             : reservationsTable(reservations, resCount));
                    break;
                case ID_BTN_TICKET:      onViewTicket(); break;
                case ID_BTN_STATS:       showOutput(statisticsText()); break;
                case ID_BTN_SORT_TIME:   onSortFlights(true); break;
                case ID_BTN_SORT_FARE:   onSortFlights(false); break;
                case ID_BTN_SORT_NAME:   onSortReservations(); break;
                case ID_BTN_CLEAR:       onClearFields(); break;
                case ID_BTN_SAVE_EXIT:
                    if (saveEverything()) {
                        MessageBoxA(hwnd, "All data saved. Thank you for using the system!",
                                    APP_TITLE.c_str(), MB_OK | MB_ICONINFORMATION);
                        DestroyWindow(hwnd);
                    }
                    break;
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            paintSeatMap(dc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_LBUTTONDOWN: {
            int row = 0, col = 0;
            int x = (short)LOWORD(lParam);
            int y = (short)HIWORD(lParam);
            if (seatAtPoint(x, y, row, col)) {
                if (flights[shownFlight].seats[row][col] == 'X') {
                    showWarning("Seat " + makeSeatName(row, col) + " is already booked.");
                } else {
                    SetWindowTextA(hSeat, makeSeatName(row, col).c_str());
                }
            }
            return 0;
        }

        case WM_CLOSE:
            saveEverything();
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    string err = loadFlights();
    if (err == "") err = loadSeats();
    if (err == "") err = loadReservations();
    if (err == "") err = checkSeatsMatch();
    if (err != "") {
        string msg = "Problem with the data files:\n\n" + err + "\n\nThe program cannot start.";
        MessageBoxA(NULL, msg.c_str(), APP_TITLE.c_str(), MB_OK | MB_ICONERROR);
        return 1;
    }

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconA(NULL, (LPCSTR)IDI_APPLICATION);
    wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "AirlineWindow";

    if (!RegisterClassA(&wc)) {
        MessageBoxA(NULL, "Could not create the window.", APP_TITLE.c_str(), MB_OK | MB_ICONERROR);
        return 1;
    }

    DWORD style = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX;
    RECT size = {0, 0, WIN_W, WIN_H};
    AdjustWindowRect(&size, style, FALSE);

    HWND window = CreateWindowExA(0, "AirlineWindow", "Airline Reservation and Management System",
                                  style, CW_USEDEFAULT, CW_USEDEFAULT,
                                  size.right - size.left, size.bottom - size.top,
                                  NULL, NULL, hInstance, NULL);
    if (window == NULL) {
        MessageBoxA(NULL, "Could not open the window.", APP_TITLE.c_str(), MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(window, nCmdShow);
    UpdateWindow(window);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    DeleteObject(uiFont);
    DeleteObject(titleFont);
    DeleteObject(monoFont);
    return 0;
}