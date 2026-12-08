/*
 * ==========================================================================
 *  PF111L Semester Project: Airline Reservation and Management System
 *  GUI VERSION (Windows API, no extra downloads needed)
 *
 *  Air University, Islamabad  |  BSSE 1st Semester
 *
 *  HOW TO COMPILE (Dev-C++ compiler, from the project folder):
 *     g++ -std=c++11 main_gui.cpp -o airline_gui.exe -mwindows -static -lgdi32
 *
 *  The data files (flights.txt, seats.txt, reservations.txt, log.txt) must
 *  be in the same folder as airline_gui.exe.
 *
 *  The program has two parts:
 *    PART 1: the logic (structures, files, booking, recursion ...). This is
 *            the same logic as the console version.
 *    PART 2: the window (buttons, text boxes, seat map drawing).
 * ==========================================================================
 */

#include <windows.h>   // Windows API (windows, buttons, text boxes)
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <stdexcept>   // runtime_error (exception handling)
#include <cstdlib>     // atoi
#include <cctype>      // toupper, isdigit, isalpha, isalnum
using namespace std;

// ---------------------------------------------------------------------------
// GLOBAL CONSTANTS (the only globals allowed: Requirement 11)
// ---------------------------------------------------------------------------
const int MAX_FLIGHTS = 20;    // most flights the system can hold
const int MAX_ROWS    = 10;    // most seat rows in one flight
const int MAX_COLS    = 6;     // most seats in one row (A to F)
const int MAX_RES     = 200;   // most reservations (Booked + Cancelled)
const int FIRST_ID    = 1001;  // first reservation number: R1001

const string FLIGHTS_FILE      = "flights.txt";
const string SEATS_FILE        = "seats.txt";
const string RESERVATIONS_FILE = "reservations.txt";
const string LOG_FILE          = "log.txt";
const string NL                = "\r\n";   // new line for Windows text boxes
const string APP_TITLE         = "Airline Reservation System";

// ---------------------------------------------------------------------------
// STRUCTURES AND ENUM CLASSES (Requirement 7)
// ---------------------------------------------------------------------------
struct Time {                  // departure time
    int hour;
    int minute;
};

struct Passenger {             // passenger details
    string name;
    string cnic;               // CNIC or passport number
    string phone;
};

struct Flight {                // one flight (contains a Time and a 2-D seat map)
    string flightNo;
    string destination;
    Time   depTime;            // nested structure
    int    fare;
    int    rows;               // rows really used (1 to MAX_ROWS)
    int    cols;               // seats per row really used (1 to MAX_COLS)
    char   seats[MAX_ROWS][MAX_COLS];   // 2-D seat map: 'O' free, 'X' booked
};

enum class Status { Booked, Cancelled };      // reservation status
enum class SortBy { Time, Fare, Name };       // sorting choices

struct Reservation {           // one reservation (contains a Passenger)
    string    id;              // e.g. R1001
    string    flightNo;
    Passenger passenger;       // nested structure
    string    seatNo;          // e.g. 1B
    Status    status;
};

// ---------------------------------------------------------------------------
// FUNCTION PROTOTYPES (Requirement 2): PART 1 (logic)
// ---------------------------------------------------------------------------
// Small helper functions
string intToString(int number);
string toUpper(string text);
string trim(string text);
bool   isAllDigits(const string& text);
string spacesToUnderscores(string text);
string underscoresToSpaces(string text);
string timeToString(const Time& t);
int    minutesOf(const Time& t);
bool   parseTime(const string& text, Time& t);
string statusToString(Status s);
string makeSeatName(int row, int col);

// Validation
bool isValidName(const string& name);
bool isValidCnic(const string& id);
bool isValidPhone(const string& phone);

// File loading, checking and saving
Flight* loadFlights(const string& file, int& count);
void   loadSeats(const string& file, Flight* flights, int count);
void   loadReservations(const string& file, Reservation res[], int& resCount, int& nextId);
void   checkSeatsMatch(const Flight* flights, int count, const Reservation res[], int resCount);
void   saveSeats(const string& file, const Flight* flights, int count);
void   saveReservations(const string& file, const Reservation res[], int resCount);
void   saveAllData(const Flight* flights, int flightCount, const Reservation res[], int resCount);
void   writeLog(const string& message);

// Searching, booking and cancelling
int    findFlightIndex(const Flight* flights, int count, const string& flightNo);
bool   parseSeat(const string& seat, const Flight& f, int& row, int& col);
void   setSeat(Flight& f, int row, int col, char symbol);
string generateReservationId(int& nextId);
int    findReservation(const Reservation res[], int resCount, const string& id);
void   makeBooking(Flight& f, int row, int col, const Passenger& p,
                   Reservation res[], int& resCount, int& nextId);
void   makeCancellation(Flight& f, Reservation& r, int row, int col);

// Recursion (Requirement 4)
int countFreeSeats(const Flight& f, int row);

// Text for the output box (const references: read only, Requirement 3)
string flightsTable(const Flight* flights, int count);
string flightDetailsText(const Flight& f);
string ticketText(const Reservation& r, const Flight& f);
string reservationsTable(const Reservation res[], int resCount);
string statisticsText(const Flight* flights, int flightCount, const Reservation res[], int resCount);

// Optional features: sorting
void sortFlights(Flight list[], int count, SortBy key);
void sortReservations(Reservation list[], int count, SortBy key);

//---- GUI-ONLY BEGIN ----
// ---------------------------------------------------------------------------
// PART 2 constants and structure (window part)
// ---------------------------------------------------------------------------
// Numbers that identify each button and text box
const int ID_BTN_FLIGHTS     = 101;
const int ID_BTN_SEARCH_NO   = 102;
const int ID_BTN_SEARCH_DEST = 103;
const int ID_BTN_SHOWMAP     = 104;
const int ID_BTN_BOOK        = 105;
const int ID_BTN_CANCEL      = 106;
const int ID_BTN_RESERV      = 107;
const int ID_BTN_TICKET      = 108;
const int ID_BTN_STATS       = 109;
const int ID_BTN_SORT_TIME   = 110;
const int ID_BTN_SORT_FARE   = 111;
const int ID_BTN_SORT_NAME   = 112;
const int ID_BTN_SAVE_EXIT   = 113;
const int ID_BTN_CLEAR       = 114;
const int ID_EDIT_FLIGHT     = 201;
const int ID_EDIT_SEAT       = 202;
const int ID_EDIT_NAME       = 203;
const int ID_EDIT_CNIC       = 204;
const int ID_EDIT_PHONE      = 205;
const int ID_EDIT_RESID      = 206;

// Size and position of things in the window
const int WIN_W  = 1100;                // window inside width
const int WIN_H  = 640;                 // window inside height
const int MAP_X  = 470;                 // seat map area: left
const int MAP_Y  = 10;                  // seat map area: top
const int MAP_W  = 620;                 // seat map area: width
const int MAP_H  = 280;                 // seat map area: height
const int GRID_X = MAP_X + 60;          // where the first seat starts (left)
const int GRID_Y = MAP_Y + 52;          // where the first seat starts (top)
const int CELL_W = 46;                  // seat box spacing (across)
const int CELL_H = 22;                  // seat box spacing (down)

// All program data lives here, so no global variables are needed.
// Windows gives our window function a pointer to this structure.
struct AppData {
    Flight*     flights;                // dynamic array of flights
    int         flightCount;
    Reservation reservations[MAX_RES];  // 1-D array of reservations
    int         resCount;
    int         nextId;                 // number for the next reservation ID
    int         shownFlight;            // flight shown on the seat map (-1 = none)
    HWND        hMain;                  // main window
    HWND        hFlightNo, hSeat, hName, hCnic, hPhone, hResId;   // text boxes
    HWND        hOutput;                // big output box
    HFONT       uiFont, titleFont, monoFont;
};

// PART 2 prototypes
string  getText(HWND box);
void    showOutput(AppData& app, const string& text);
void    showWarning(AppData& app, const string& message);
RECT    seatMapRect();
void    repaintSeatMap(AppData& app);
bool    seatAtPoint(const AppData& app, int x, int y, int& row, int& col);
void    paintSeatMap(HDC dc, const AppData& app);
HWND    makeControl(HWND parent, const char* cls, const char* text, DWORD style, DWORD exStyle,
                    int x, int y, int w, int ht, int id, HFONT font);
void    createControls(HWND parent, AppData& app);
void    onDisplayFlights(AppData& app);
void    onSearchNumber(AppData& app);
void    onSearchDestination(AppData& app);
void    onShowSeatMap(AppData& app);
void    onBook(AppData& app);
void    onCancel(AppData& app);
void    onViewReservations(AppData& app);
void    onViewTicket(AppData& app);
void    onStatistics(AppData& app);
void    onSortFlights(AppData& app, SortBy key);
void    onSortReservations(AppData& app);
void    onClearFields(AppData& app);
bool    saveEverything(AppData& app);
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
//---- GUI-ONLY END ----


// ###########################################################################
//  PART 1: LOGIC (no windows here)
// ###########################################################################

// ===========================================================================
//  SMALL HELPER FUNCTIONS
// ===========================================================================

// Convert an int to a string (works on every Dev-C++ version)
string intToString(int number) {
    ostringstream out;
    out << number;
    return out.str();
}

// Make a copy of the text in capital letters (for case-insensitive compare)
string toUpper(string text) {
    for (size_t i = 0; i < text.length(); i++) {
        text[i] = (char)toupper((unsigned char)text[i]);
    }
    return text;
}

// Remove spaces from the start and end of the text
string trim(string text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) {
        return "";
    }
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// True if the text is not empty and has only digits 0-9
bool isAllDigits(const string& text) {
    if (text.empty()) {
        return false;
    }
    for (size_t i = 0; i < text.length(); i++) {
        if (!isdigit((unsigned char)text[i])) {
            return false;
        }
    }
    return true;
}

// "Adam Afridi" -> "Adam_Afridi" (used when writing to files)
string spacesToUnderscores(string text) {
    for (size_t i = 0; i < text.length(); i++) {
        if (text[i] == ' ') {
            text[i] = '_';
        }
    }
    return text;
}

// "Adam_Afridi" -> "Adam Afridi" (used when reading from files)
string underscoresToSpaces(string text) {
    for (size_t i = 0; i < text.length(); i++) {
        if (text[i] == '_') {
            text[i] = ' ';
        }
    }
    return text;
}

// Time -> "08:30"
string timeToString(const Time& t) {
    ostringstream out;
    out << setfill('0') << setw(2) << t.hour << ":" << setw(2) << t.minute;
    return out.str();
}

// Time -> minutes since midnight (makes comparing times easy)
int minutesOf(const Time& t) {
    return t.hour * 60 + t.minute;
}

// Read "HH:MM" into a Time. Returns false if the text is not a valid time.
bool parseTime(const string& text, Time& t) {
    if (text.length() != 5 || text[2] != ':') {
        return false;
    }
    string hh = text.substr(0, 2);
    string mm = text.substr(3, 2);
    if (!isAllDigits(hh) || !isAllDigits(mm)) {
        return false;
    }
    int h = atoi(hh.c_str());
    int m = atoi(mm.c_str());
    if (h > 23 || m > 59) {
        return false;
    }
    t.hour = h;
    t.minute = m;
    return true;
}

// Status -> text
string statusToString(Status s) {
    if (s == Status::Booked) {
        return "Booked";
    }
    return "Cancelled";
}

// row 0, col 1  ->  "1B"
string makeSeatName(int row, int col) {
    return intToString(row + 1) + (char)('A' + col);
}


// ===========================================================================
//  VALIDATION
// ===========================================================================

// Name: letters and spaces only, with at least one letter
bool isValidName(const string& name) {
    bool hasLetter = false;
    for (size_t i = 0; i < name.length(); i++) {
        if (isalpha((unsigned char)name[i])) {
            hasLetter = true;
        } else if (name[i] != ' ') {
            return false;
        }
    }
    return hasLetter;
}

// CNIC = exactly 13 digits. Passport = 6 to 15 letters/digits.
bool isValidCnic(const string& id) {
    if (isAllDigits(id)) {
        return id.length() == 13;          // all digits means it must be a CNIC
    }
    if (id.length() < 6 || id.length() > 15) {
        return false;
    }
    for (size_t i = 0; i < id.length(); i++) {
        if (!isalnum((unsigned char)id[i])) {
            return false;
        }
    }
    return true;                           // passport number
}

// Phone = exactly 11 digits (e.g. 03001234567)
bool isValidPhone(const string& phone) {
    return isAllDigits(phone) && phone.length() == 11;
}


// ===========================================================================
//  FILE LOADING, CHECKING AND SAVING (Requirements 9 and 10)
// ===========================================================================

// Read flights.txt. The first line is the number of flights; memory for that
// many flights is created with new (Requirement 8). Throws on any problem.
Flight* loadFlights(const string& file, int& count) {
    ifstream in(file.c_str());
    if (!in) {
        throw runtime_error("Cannot open " + file +
                            ".\nMake sure it is in the same folder as the program.");
    }

    int n = 0;
    if (!(in >> n)) {
        throw runtime_error(file + ": the first line must be the number of flights.");
    }
    if (n < 1 || n > MAX_FLIGHTS) {
        throw runtime_error(file + ": number of flights must be from 1 to " +
                            intToString(MAX_FLIGHTS) + ".");
    }

    Flight* list = new Flight[n];          // dynamic memory

    try {
        for (int i = 0; i < n; i++) {
            string lineName = "flight " + intToString(i + 1);
            string timeText;
            string dest;
            int rows = 0, cols = 0, fare = 0;

            if (!(in >> list[i].flightNo >> dest >> timeText >> fare >> rows >> cols)) {
                throw runtime_error(file + ": " + lineName + " is missing data or has wrong format.");
            }
            if (!parseTime(timeText, list[i].depTime)) {
                throw runtime_error(file + ": " + lineName + " has an invalid time (use HH:MM).");
            }
            if (fare <= 0) {
                throw runtime_error(file + ": " + lineName + " has an invalid fare.");
            }
            if (rows < 1 || rows > MAX_ROWS || cols < 1 || cols > MAX_COLS) {
                throw runtime_error(file + ": " + lineName + " has invalid rows/columns (max " +
                                    intToString(MAX_ROWS) + " x " + intToString(MAX_COLS) + ").");
            }
            for (int j = 0; j < i; j++) {      // no repeated flight numbers
                if (toUpper(list[j].flightNo) == toUpper(list[i].flightNo)) {
                    throw runtime_error(file + ": flight number " + list[i].flightNo + " is repeated.");
                }
            }

            list[i].destination = underscoresToSpaces(dest);
            list[i].fare = fare;
            list[i].rows = rows;
            list[i].cols = cols;

            // Start with every seat free
            for (int r = 0; r < MAX_ROWS; r++) {
                for (int c = 0; c < MAX_COLS; c++) {
                    list[i].seats[r][c] = 'O';
                }
            }
        }
    } catch (...) {
        delete[] list;                     // do not leak memory when loading fails
        throw;                             // pass the error on to the caller
    }

    count = n;
    return list;
}

// Read seats.txt into each flight's 2-D seat map. A missing file means all seats are free.
void loadSeats(const string& file, Flight* flights, int count) {
    ifstream in(file.c_str());
    if (!in) {
        return;                            // no file yet: every seat stays free
    }

    string flightNo;
    while (in >> flightNo) {
        int index = findFlightIndex(flights, count, flightNo);
        if (index == -1) {
            throw runtime_error(file + ": unknown flight number " + flightNo + ".");
        }
        Flight& f = flights[index];
        for (int r = 0; r < f.rows; r++) {
            string line;
            if (!(in >> line)) {
                throw runtime_error(file + ": flight " + flightNo + " has too few seat rows.");
            }
            if ((int)line.length() != f.cols) {
                throw runtime_error(file + ": flight " + flightNo + ", row " +
                                    intToString(r + 1) + " must have " +
                                    intToString(f.cols) + " seats.");
            }
            for (int c = 0; c < f.cols; c++) {
                if (line[c] != 'O' && line[c] != 'X') {
                    throw runtime_error(file + ": flight " + flightNo +
                                        " has a seat that is not O or X.");
                }
                f.seats[r][c] = line[c];
            }
        }
    }
}

// Read reservations.txt into the reservation array. Missing file = no reservations yet.
void loadReservations(const string& file, Reservation res[], int& resCount, int& nextId) {
    resCount = 0;
    nextId = FIRST_ID;

    ifstream in(file.c_str());
    if (!in) {
        return;                            // no file yet: start with no reservations
    }

    string line;
    int lineNo = 0;
    int highest = FIRST_ID - 1;            // highest reservation number seen

    while (getline(in, line)) {
        lineNo++;
        if (trim(line) == "") {
            continue;                      // skip empty lines
        }
        if (resCount >= MAX_RES) {
            throw runtime_error(file + ": more than " + intToString(MAX_RES) + " reservations.");
        }

        istringstream parts(line);
        string id, flightNo, name, cnic, phone, seat, statusText, extra;
        if (!(parts >> id >> flightNo >> name >> cnic >> phone >> seat >> statusText) ||
            (parts >> extra)) {
            throw runtime_error(file + " line " + intToString(lineNo) +
                                " is not in the correct format.");
        }

        // The ID must look like R1001
        if (id.length() < 2 || id.length() > 9 || id[0] != 'R' || !isAllDigits(id.substr(1))) {
            throw runtime_error(file + " line " + intToString(lineNo) + ": bad reservation ID " + id + ".");
        }
        if (findReservation(res, resCount, id) != -1) {
            throw runtime_error(file + " line " + intToString(lineNo) + ": ID " + id + " is repeated.");
        }

        Reservation& r = res[resCount];
        if (statusText == "Booked") {
            r.status = Status::Booked;
        } else if (statusText == "Cancelled") {
            r.status = Status::Cancelled;
        } else {
            throw runtime_error(file + " line " + intToString(lineNo) +
                                ": status must be Booked or Cancelled.");
        }

        r.id = id;
        r.flightNo = flightNo;
        r.passenger.name = underscoresToSpaces(name);
        r.passenger.cnic = cnic;
        r.passenger.phone = phone;
        r.seatNo = seat;
        resCount++;

        int number = atoi(id.substr(1).c_str());
        if (number > highest) {
            highest = number;
        }
    }
    nextId = highest + 1;                  // IDs are never reused
}

// Make sure seats.txt and reservations.txt agree with each other.
void checkSeatsMatch(const Flight* flights, int count, const Reservation res[], int resCount) {
    // Every reservation must point to a real flight and a real seat
    for (int i = 0; i < resCount; i++) {
        int index = findFlightIndex(flights, count, res[i].flightNo);
        if (index == -1) {
            throw runtime_error("Reservation " + res[i].id + " uses unknown flight " +
                                res[i].flightNo + ".");
        }
        int row = 0, col = 0;
        if (!parseSeat(res[i].seatNo, flights[index], row, col)) {
            throw runtime_error("Reservation " + res[i].id + " has an invalid seat " +
                                res[i].seatNo + ".");
        }
        if (res[i].status == Status::Booked && flights[index].seats[row][col] != 'X') {
            throw runtime_error("Reservation " + res[i].id + " is Booked but seat " +
                                res[i].seatNo + " is free in the seat file.");
        }
    }

    // For each flight, the number of X seats must equal the number of Booked reservations
    for (int f = 0; f < count; f++) {
        int booked = 0;
        for (int r = 0; r < flights[f].rows; r++) {
            for (int c = 0; c < flights[f].cols; c++) {
                if (flights[f].seats[r][c] == 'X') {
                    booked++;
                }
            }
        }
        int fromReservations = 0;
        for (int i = 0; i < resCount; i++) {
            if (res[i].status == Status::Booked &&
                findFlightIndex(flights, count, res[i].flightNo) == f) {
                fromReservations++;
            }
        }
        if (booked != fromReservations) {
            throw runtime_error("Flight " + flights[f].flightNo + ": the seat map shows " +
                                intToString(booked) + " booked seats but the reservations show " +
                                intToString(fromReservations) + ".");
        }
    }
}

// Write the seat maps to seats.txt (the whole file is rewritten)
void saveSeats(const string& file, const Flight* flights, int count) {
    ofstream out(file.c_str());
    if (!out) {
        throw runtime_error("Cannot write to " + file + ".");
    }
    for (int i = 0; i < count; i++) {
        out << flights[i].flightNo << "\n";
        for (int r = 0; r < flights[i].rows; r++) {
            for (int c = 0; c < flights[i].cols; c++) {
                out << flights[i].seats[r][c];
            }
            out << "\n";
        }
    }
    if (!out) {
        throw runtime_error("A problem occurred while writing " + file + ".");
    }
}

// Write all reservations to reservations.txt (names use underscores)
void saveReservations(const string& file, const Reservation res[], int resCount) {
    ofstream out(file.c_str());
    if (!out) {
        throw runtime_error("Cannot write to " + file + ".");
    }
    for (int i = 0; i < resCount; i++) {
        out << res[i].id << " "
            << res[i].flightNo << " "
            << spacesToUnderscores(res[i].passenger.name) << " "
            << res[i].passenger.cnic << " "
            << res[i].passenger.phone << " "
            << res[i].seatNo << " "
            << statusToString(res[i].status) << "\n";
    }
    if (!out) {
        throw runtime_error("A problem occurred while writing " + file + ".");
    }
}

// Save seats and reservations together
void saveAllData(const Flight* flights, int flightCount, const Reservation res[], int resCount) {
    saveSeats(SEATS_FILE, flights, flightCount);
    saveReservations(RESERVATIONS_FILE, res, resCount);
}

// Add one line at the END of log.txt (append mode, Requirement 9)
void writeLog(const string& message) {
    ofstream out(LOG_FILE.c_str(), ios::app);
    if (out) {
        out << message << "\n";
    }
}


// ===========================================================================
//  SEARCHING, BOOKING AND CANCELLING
// ===========================================================================

// Find a flight by number (not case-sensitive). Returns -1 if not found.
int findFlightIndex(const Flight* flights, int count, const string& flightNo) {
    string wanted = toUpper(flightNo);
    for (int i = 0; i < count; i++) {
        if (toUpper(flights[i].flightNo) == wanted) {
            return i;
        }
    }
    return -1;
}

// Turn text like "3B" into row and column numbers (starting at 0).
// row and col are passed by reference so the function can give two answers.
bool parseSeat(const string& seat, const Flight& f, int& row, int& col) {
    string text = toUpper(trim(seat));
    if (text.length() < 2 || text.length() > 3) {
        return false;
    }
    string numberPart = text.substr(0, text.length() - 1);
    char letter = text[text.length() - 1];
    if (!isAllDigits(numberPart)) {
        return false;
    }
    int rowNumber = atoi(numberPart.c_str());
    if (rowNumber < 1 || rowNumber > f.rows) {
        return false;
    }
    if (letter < 'A' || letter >= 'A' + f.cols) {
        return false;
    }
    row = rowNumber - 1;
    col = letter - 'A';
    return true;
}

// Put 'O' or 'X' into one seat. The flight is passed by reference so the real flight changes.
void setSeat(Flight& f, int row, int col, char symbol) {
    f.seats[row][col] = symbol;
}

// Create IDs R1001, R1002, ... nextId is a reference, so it goes up for the next call.
string generateReservationId(int& nextId) {
    string id = "R" + intToString(nextId);
    nextId++;
    return id;
}

// Find a reservation by ID (not case-sensitive). Returns -1 if not found.
int findReservation(const Reservation res[], int resCount, const string& id) {
    string wanted = toUpper(id);
    for (int i = 0; i < resCount; i++) {
        if (toUpper(res[i].id) == wanted) {
            return i;
        }
    }
    return -1;
}

// Create a new reservation in the next empty slot and mark the seat booked.
// Flight, array, resCount and nextId are all passed by reference (Requirement 3).
void makeBooking(Flight& f, int row, int col, const Passenger& p,
                 Reservation res[], int& resCount, int& nextId) {
    Reservation& r = res[resCount];        // reference to the next empty slot
    r.id = generateReservationId(nextId);
    r.flightNo = f.flightNo;
    r.passenger = p;
    r.seatNo = makeSeatName(row, col);
    r.status = Status::Booked;
    setSeat(f, row, col, 'X');             // the seat is now taken
    resCount++;
    writeLog("Booking " + r.id + " confirmed.");
}

// Cancel a reservation: status becomes Cancelled and the seat is free again.
void makeCancellation(Flight& f, Reservation& r, int row, int col) {
    r.status = Status::Cancelled;
    setSeat(f, row, col, 'O');
    writeLog("Reservation " + r.id + " cancelled.");
}


// ===========================================================================
//  RECURSIVE FUNCTION (Requirement 4)
// ===========================================================================

// Count the free seats from the given row to the last row.
// Free seats in this row + free seats in all the rows after it.
int countFreeSeats(const Flight& f, int row) {
    if (row >= f.rows) {                   // base case: no more rows
        return 0;
    }
    int freeInThisRow = 0;
    for (int c = 0; c < f.cols; c++) {
        if (f.seats[row][c] == 'O') {
            freeInThisRow++;
        }
    }
    return freeInThisRow + countFreeSeats(f, row + 1);   // recursive call
}


// ===========================================================================
//  TEXT FOR THE OUTPUT BOX
// ===========================================================================

// Table of flights
string flightsTable(const Flight* flights, int count) {
    ostringstream out;
    out << "FLIGHT LIST" << NL << NL;
    out << left
        << setw(10) << "Flight"
        << setw(14) << "Destination"
        << setw(8)  << "Time"
        << setw(10) << "Fare"
        << "Free/Total" << NL;
    out << "---------------------------------------------------" << NL;
    for (int i = 0; i < count; i++) {
        int total = flights[i].rows * flights[i].cols;
        int freeSeats = countFreeSeats(flights[i], 0);   // recursive call
        out << left
            << setw(10) << flights[i].flightNo
            << setw(14) << flights[i].destination
            << setw(8)  << timeToString(flights[i].depTime)
            << setw(10) << flights[i].fare
            << freeSeats << "/" << total << NL;
    }
    return out.str();
}

// Full details of one flight
string flightDetailsText(const Flight& f) {
    ostringstream out;
    out << "--------------------------------" << NL;
    out << "Flight Number : " << f.flightNo << NL;
    out << "Destination   : " << f.destination << NL;
    out << "Departure     : " << timeToString(f.depTime) << NL;
    out << "Fare          : Rs. " << f.fare << NL;
    out << "Seats         : " << countFreeSeats(f, 0) << " free out of "
        << f.rows * f.cols << NL;
    out << "--------------------------------" << NL;
    return out.str();
}

// One ticket
string ticketText(const Reservation& r, const Flight& f) {
    ostringstream out;
    out << "==============================" << NL;
    out << "         AIRLINE TICKET" << NL;
    out << "==============================" << NL;
    out << "Reservation ID : " << r.id << NL;
    out << "Status         : " << statusToString(r.status) << NL;
    out << "Passenger      : " << r.passenger.name << NL;
    out << "CNIC/Passport  : " << r.passenger.cnic << NL;
    out << "Phone          : " << r.passenger.phone << NL;
    out << "Flight         : " << f.flightNo << NL;
    out << "Destination    : " << f.destination << NL;
    out << "Departure      : " << timeToString(f.depTime) << NL;
    out << "Seat           : " << r.seatNo << NL;
    out << "Fare           : Rs. " << f.fare << NL;
    out << "==============================" << NL;
    return out.str();
}

// Table of reservations; Booked and Cancelled are shown clearly
string reservationsTable(const Reservation res[], int resCount) {
    ostringstream out;
    int booked = 0;
    int cancelled = 0;
    out << "ALL RESERVATIONS" << NL << NL;
    out << left
        << setw(7)  << "ID"
        << setw(7)  << "Flight"
        << setw(5)  << "Seat"
        << setw(19) << "Name"
        << setw(15) << "CNIC/Passport"
        << setw(13) << "Phone"
        << "Status" << NL;
    out << "---------------------------------------------------------------------------" << NL;
    for (int i = 0; i < resCount; i++) {
        string name = res[i].passenger.name;
        if (name.length() > 18) {
            name = name.substr(0, 18);     // keep the columns neat
        }
        out << left
            << setw(7)  << res[i].id
            << setw(7)  << res[i].flightNo
            << setw(5)  << res[i].seatNo
            << setw(19) << name
            << setw(15) << res[i].passenger.cnic
            << setw(13) << res[i].passenger.phone
            << statusToString(res[i].status) << NL;
        if (res[i].status == Status::Booked) {
            booked++;
        } else {
            cancelled++;
        }
    }
    out << "---------------------------------------------------------------------------" << NL;
    out << "Booked: " << booked << "   Cancelled: " << cancelled << NL;
    return out.str();
}

// Bookings per flight, income, most popular destination, and a text bar chart
string statisticsText(const Flight* flights, int flightCount, const Reservation res[], int resCount) {
    int bookings[MAX_FLIGHTS];             // 1-D arrays for statistics (Requirement 5)
    int income[MAX_FLIGHTS];
    int destTotal[MAX_FLIGHTS];
    for (int i = 0; i < flightCount; i++) {
        bookings[i] = 0;
        income[i] = 0;
        destTotal[i] = 0;
    }

    // Count only Booked reservations (cancelled ones are ignored)
    int totalBookings = 0;
    int totalIncome = 0;
    for (int i = 0; i < resCount; i++) {
        if (res[i].status == Status::Booked) {
            int index = findFlightIndex(flights, flightCount, res[i].flightNo);
            if (index != -1) {
                bookings[index]++;
                income[index] += flights[index].fare;
                totalBookings++;
                totalIncome += flights[index].fare;
            }
        }
    }

    ostringstream out;
    out << "========== STATISTICS ==========" << NL << NL;
    out << "Bookings per flight:" << NL;
    for (int i = 0; i < flightCount; i++) {
        out << left << setw(8) << flights[i].flightNo
            << setw(12) << flights[i].destination << "| ";
        for (int k = 0; k < bookings[i]; k++) {
            out << '*';
        }
        out << " " << bookings[i] << NL;
    }

    out << NL << "Income per flight (Booked only):" << NL;
    for (int i = 0; i < flightCount; i++) {
        out << left << setw(8) << flights[i].flightNo
            << setw(12) << flights[i].destination
            << "Rs. " << income[i] << NL;
    }
    out << NL << "Total bookings: " << totalBookings << NL;
    out << "Total income  : Rs. " << totalIncome << NL;

    // Most popular destination: add up bookings of flights that share a destination
    for (int i = 0; i < flightCount; i++) {
        for (int j = 0; j < flightCount; j++) {
            if (toUpper(flights[i].destination) == toUpper(flights[j].destination)) {
                destTotal[i] += bookings[j];
            }
        }
    }
    int best = 0;
    for (int i = 1; i < flightCount; i++) {
        if (destTotal[i] > destTotal[best]) {
            best = i;
        }
    }
    if (totalBookings == 0) {
        out << "Most popular destination: none yet (no bookings)" << NL;
    } else {
        out << "Most popular destination: " << flights[best].destination
            << " (" << destTotal[best] << " bookings)" << NL;
    }
    return out.str();
}


// ===========================================================================
//  OPTIONAL FEATURE: SORTING
// ===========================================================================

// Bubble sort flights by time or fare (SortBy::Time or SortBy::Fare)
void sortFlights(Flight list[], int count, SortBy key) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            bool swapNeeded = false;
            if (key == SortBy::Time) {
                swapNeeded = minutesOf(list[j].depTime) > minutesOf(list[j + 1].depTime);
            } else if (key == SortBy::Fare) {
                swapNeeded = list[j].fare > list[j + 1].fare;
            }
            if (swapNeeded) {
                Flight temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
        }
    }
}

// Bubble sort reservations by passenger name (SortBy::Name)
void sortReservations(Reservation list[], int count, SortBy key) {
    if (key != SortBy::Name) {
        return;                            // only name sorting is needed for reservations
    }
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            if (toUpper(list[j].passenger.name) > toUpper(list[j + 1].passenger.name)) {
                Reservation temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
        }
    }
}


// ###########################################################################
//  PART 2: THE WINDOW (GUI)
// ###########################################################################

// ===========================================================================
//  SMALL WINDOW HELPERS
// ===========================================================================

// Read the text typed in a text box (spaces at the ends removed)
string getText(HWND box) {
    char buffer[256];
    GetWindowTextA(box, buffer, 256);
    return trim(string(buffer));
}

// Show text in the big output box
void showOutput(AppData& app, const string& text) {
    SetWindowTextA(app.hOutput, text.c_str());
}

// Show a warning message box
void showWarning(AppData& app, const string& message) {
    MessageBoxA(app.hMain, message.c_str(), APP_TITLE.c_str(), MB_OK | MB_ICONWARNING);
}

// The rectangle of the seat map area
RECT seatMapRect() {
    RECT area;
    area.left = MAP_X;
    area.top = MAP_Y;
    area.right = MAP_X + MAP_W;
    area.bottom = MAP_Y + MAP_H;
    return area;
}

// Ask Windows to draw the seat map again
void repaintSeatMap(AppData& app) {
    RECT area = seatMapRect();
    InvalidateRect(app.hMain, &area, FALSE);
}

// Find which seat is under the mouse (x, y). Returns false if there is none.
bool seatAtPoint(const AppData& app, int x, int y, int& row, int& col) {
    if (app.shownFlight < 0) {
        return false;
    }
    const Flight& f = app.flights[app.shownFlight];
    x = x - GRID_X;
    y = y - GRID_Y;
    if (x < 0 || y < 0) {
        return false;
    }
    int c = x / CELL_W;
    int r = y / CELL_H;
    if (r >= f.rows || c >= f.cols) {
        return false;
    }
    if (x % CELL_W >= CELL_W - 6 || y % CELL_H >= CELL_H - 3) {
        return false;                      // the click was in the gap between seats
    }
    row = r;
    col = c;
    return true;
}

// Draw the seat map: green = free, red = booked, blue = chosen seat
void paintSeatMap(HDC dc, const AppData& app) {
    RECT area = seatMapRect();
    HBRUSH white  = CreateSolidBrush(RGB(255, 255, 255));
    HBRUSH green  = CreateSolidBrush(RGB(46, 160, 67));
    HBRUSH red    = CreateSolidBrush(RGB(200, 50, 50));
    HBRUSH blue   = CreateSolidBrush(RGB(30, 90, 200));
    HBRUSH border = CreateSolidBrush(RGB(120, 120, 120));

    FillRect(dc, &area, white);
    FrameRect(dc, &area, border);
    SetBkMode(dc, TRANSPARENT);
    HFONT oldFont = (HFONT)SelectObject(dc, app.uiFont);
    SetTextColor(dc, RGB(0, 0, 0));

    if (app.shownFlight < 0) {
        string msg = "SEAT MAP: type a flight number, then click 'Show Seat Map'.";
        TextOutA(dc, MAP_X + 15, MAP_Y + 15, msg.c_str(), (int)msg.length());
    } else {
        const Flight& f = app.flights[app.shownFlight];

        // Title line
        string title = "Flight " + f.flightNo + " to " + f.destination +
                       "   |   " + timeToString(f.depTime) +
                       "   |   Rs. " + intToString(f.fare) +
                       "   |   Free seats: " + intToString(countFreeSeats(f, 0)) +
                       "/" + intToString(f.rows * f.cols);
        TextOutA(dc, MAP_X + 15, MAP_Y + 10, title.c_str(), (int)title.length());

        // Which seat is typed in the seat box? It is drawn in blue.
        int selRow = -1;
        int selCol = -1;
        int tryRow = 0;
        int tryCol = 0;
        if (parseSeat(getText(app.hSeat), f, tryRow, tryCol)) {
            selRow = tryRow;
            selCol = tryCol;
        }

        // Column letters (A, B, C ...)
        for (int c = 0; c < f.cols; c++) {
            string letter(1, (char)('A' + c));
            TextOutA(dc, GRID_X + c * CELL_W + 16, GRID_Y - 22, letter.c_str(), 1);
        }

        // Rows of seats
        for (int r = 0; r < f.rows; r++) {
            string rowNumber = intToString(r + 1);
            TextOutA(dc, MAP_X + 25, GRID_Y + r * CELL_H + 3, rowNumber.c_str(), (int)rowNumber.length());

            for (int c = 0; c < f.cols; c++) {
                RECT cell;
                cell.left = GRID_X + c * CELL_W;
                cell.top = GRID_Y + r * CELL_H;
                cell.right = cell.left + CELL_W - 6;
                cell.bottom = cell.top + CELL_H - 3;

                HBRUSH paint = green;
                if (f.seats[r][c] == 'X') {
                    paint = red;
                } else if (r == selRow && c == selCol) {
                    paint = blue;
                }
                FillRect(dc, &cell, paint);

                string label = makeSeatName(r, c);
                SetTextColor(dc, RGB(255, 255, 255));
                DrawTextA(dc, label.c_str(), -1, &cell, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
        }

        // Legend (what the colours mean)
        SetTextColor(dc, RGB(0, 0, 0));
        int legendX = GRID_X + MAX_COLS * CELL_W + 30;
        RECT box1 = { legendX, GRID_Y, legendX + 22, GRID_Y + 16 };
        RECT box2 = { legendX, GRID_Y + 30, legendX + 22, GRID_Y + 46 };
        RECT box3 = { legendX, GRID_Y + 60, legendX + 22, GRID_Y + 76 };
        FillRect(dc, &box1, green);
        FillRect(dc, &box2, red);
        FillRect(dc, &box3, blue);
        TextOutA(dc, legendX + 32, GRID_Y, "Available", 9);
        TextOutA(dc, legendX + 32, GRID_Y + 30, "Booked", 6);
        TextOutA(dc, legendX + 32, GRID_Y + 60, "Your choice", 11);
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


// ===========================================================================
//  CREATING THE BUTTONS AND TEXT BOXES
// ===========================================================================

// Create one control (button, text box, label) inside the window
HWND makeControl(HWND parent, const char* cls, const char* text, DWORD style, DWORD exStyle,
                 int x, int y, int w, int ht, int id, HFONT font) {
    HWND control = CreateWindowExA(exStyle, cls, text, style | WS_CHILD | WS_VISIBLE,
                                   x, y, w, ht, parent, (HMENU)(INT_PTR)id,
                                   GetModuleHandleA(NULL), NULL);
    SendMessageA(control, WM_SETFONT, (WPARAM)font, TRUE);
    return control;
}

// Build everything inside the main window
void createControls(HWND parent, AppData& app) {
    // Fonts
    app.uiFont = CreateFontA(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    app.titleFont = CreateFontA(-22, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    app.monoFont = CreateFontA(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                               FIXED_PITCH | FF_MODERN, "Courier New");

    // Title
    makeControl(parent, "STATIC", "AIRLINE RESERVATION", SS_LEFT, 0, 10, 10, 440, 30, 0, app.titleFont);

    // Menu buttons (two 1-D arrays: the text and the ID of each button)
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
                    10, 50 + i * 40, 190, 34, buttonId[i], app.uiFont);
    }

    // Labels and text boxes (the form)
    const char* labelText[6] = {
        "Flight No. / Destination:", "Seat (e.g. 3B), or click the map:",
        "Passenger Full Name:", "CNIC (13 digits) / Passport:",
        "Phone (11 digits):", "Reservation ID (e.g. R1001):"
    };
    int editId[6] = {
        ID_EDIT_FLIGHT, ID_EDIT_SEAT, ID_EDIT_NAME,
        ID_EDIT_CNIC, ID_EDIT_PHONE, ID_EDIT_RESID
    };
    int limit[6] = { 20, 3, 30, 15, 11, 9 };      // longest text allowed in each box
    HWND* boxes[6] = { &app.hFlightNo, &app.hSeat, &app.hName, &app.hCnic, &app.hPhone, &app.hResId };
    for (int i = 0; i < 6; i++) {
        int y = 50 + i * 58;
        makeControl(parent, "STATIC", labelText[i], SS_LEFT, 0, 220, y, 235, 18, 0, app.uiFont);
        *boxes[i] = makeControl(parent, "EDIT", "", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE,
                                220, y + 20, 235, 26, editId[i], app.uiFont);
        SendMessageA(*boxes[i], EM_SETLIMITTEXT, limit[i], 0);
    }

    makeControl(parent, "BUTTON", "Clear Fields", BS_PUSHBUTTON | WS_TABSTOP, 0,
                220, 405, 235, 34, ID_BTN_CLEAR, app.uiFont);

    makeControl(parent, "STATIC",
                "How to book:\n1. Type the flight number and click 'Show Seat Map'.\n"
                "2. Click a green seat.\n3. Fill in the passenger details.\n"
                "4. Click 'Book a Ticket'.\n\nTo cancel or view a ticket, type the Reservation ID.",
                SS_LEFT, 0, 220, 455, 235, 150, 0, app.uiFont);

    // The big output box (read only, fixed-width font so tables line up)
    app.hOutput = makeControl(parent, "EDIT", "",
                              ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL |
                              WS_VSCROLL | WS_HSCROLL, WS_EX_CLIENTEDGE,
                              MAP_X, 300, MAP_W, 330, 0, app.monoFont);
    SendMessageA(app.hOutput, EM_SETLIMITTEXT, 1000000, 0);

    showOutput(app, "Welcome to the Airline Reservation System." + NL + NL +
                    intToString(app.flightCount) + " flights and " +
                    intToString(app.resCount) + " reservations were loaded." + NL + NL +
                    "Use the buttons on the left to begin.");
}


// ===========================================================================
//  WHAT EACH BUTTON DOES
// ===========================================================================

// Button: Display All Flights
void onDisplayFlights(AppData& app) {
    showOutput(app, flightsTable(app.flights, app.flightCount));
}

// Button: Search by Flight No.
void onSearchNumber(AppData& app) {
    string flightNo = getText(app.hFlightNo);
    if (flightNo == "") {
        showWarning(app, "Please type a flight number in the first box.");
        return;
    }
    int index = findFlightIndex(app.flights, app.flightCount, flightNo);
    if (index == -1) {
        showOutput(app, "No flight found with number " + flightNo + ".");
        return;
    }
    app.shownFlight = index;
    repaintSeatMap(app);
    showOutput(app, "SEARCH RESULT" + NL + NL + flightDetailsText(app.flights[index]));
}

// Button: Search by Destination (matches any destination that contains the text)
void onSearchDestination(AppData& app) {
    string key = getText(app.hFlightNo);
    if (key == "") {
        showWarning(app, "Please type a destination in the first box.");
        return;
    }
    string wanted = toUpper(key);
    string result = "SEARCH RESULT" + NL + NL;
    int found = 0;
    for (int i = 0; i < app.flightCount; i++) {
        if (toUpper(app.flights[i].destination).find(wanted) != string::npos) {
            result += flightDetailsText(app.flights[i]) + NL;
            found++;
        }
    }
    if (found == 0) {
        result = "No flights found for destination: " + key;
    }
    showOutput(app, result);
}

// Button: Show Seat Map
void onShowSeatMap(AppData& app) {
    string flightNo = getText(app.hFlightNo);
    if (flightNo == "") {
        showWarning(app, "Please type a flight number in the first box.");
        return;
    }
    int index = findFlightIndex(app.flights, app.flightCount, flightNo);
    if (index == -1) {
        showWarning(app, "No flight found with number " + flightNo + ".");
        return;
    }
    app.shownFlight = index;
    repaintSeatMap(app);
    showOutput(app, flightDetailsText(app.flights[index]));
}

// Button: Book a Ticket
void onBook(AppData& app) {
    // Step 1: which flight?
    string flightNo = getText(app.hFlightNo);
    if (flightNo == "") {
        showWarning(app, "Please type a flight number in the first box.");
        return;
    }
    int index = findFlightIndex(app.flights, app.flightCount, flightNo);
    if (index == -1) {
        showWarning(app, "No flight found with number " + flightNo + ".");
        return;
    }
    if (app.resCount >= MAX_RES) {
        showWarning(app, "The reservation list is full. No more tickets can be booked.");
        return;
    }
    Flight& f = app.flights[index];        // reference to the chosen flight
    app.shownFlight = index;
    repaintSeatMap(app);
    if (countFreeSeats(f, 0) == 0) {
        showWarning(app, "Sorry, flight " + f.flightNo + " is full.");
        return;
    }

    // Step 2: which seat? It must be valid and free (prevents double booking)
    int row = 0;
    int col = 0;
    if (!parseSeat(getText(app.hSeat), f, row, col)) {
        showWarning(app, "Invalid seat number!\nUse a row number and a letter, like 3B\n(rows 1 to " +
                         intToString(f.rows) + ", letters A to " + string(1, (char)('A' + f.cols - 1)) + ").");
        SetFocus(app.hSeat);
        return;
    }
    if (f.seats[row][col] == 'X') {
        showWarning(app, "Seat " + makeSeatName(row, col) + " is already booked.\nPlease choose another seat.");
        SetFocus(app.hSeat);
        return;
    }

    // Step 3: passenger details
    Passenger p;
    p.name = getText(app.hName);
    if (!isValidName(p.name)) {
        showWarning(app, "Please enter the passenger's name (letters and spaces only).");
        SetFocus(app.hName);
        return;
    }
    p.cnic = toUpper(getText(app.hCnic));
    if (!isValidCnic(p.cnic)) {
        showWarning(app, "Invalid CNIC / passport.\nA CNIC has 13 digits; a passport has 6 to 15 letters or digits.");
        SetFocus(app.hCnic);
        return;
    }
    p.phone = getText(app.hPhone);
    if (!isValidPhone(p.phone)) {
        showWarning(app, "Invalid phone number.\nEnter 11 digits, like 03001234567.");
        SetFocus(app.hPhone);
        return;
    }

    // Step 4: ask the user to confirm
    string question = "Book seat " + makeSeatName(row, col) + " on flight " + f.flightNo +
                      " to " + f.destination + "?\n\nPassenger: " + p.name +
                      "\nFare: Rs. " + intToString(f.fare);
    if (MessageBoxA(app.hMain, question.c_str(), "Confirm Booking",
                    MB_YESNO | MB_ICONQUESTION) != IDYES) {
        showOutput(app, "Booking not confirmed. The seat is still free.");
        return;
    }

    // Step 5: make the booking
    makeBooking(f, row, col, p, app.reservations, app.resCount, app.nextId);
    const Reservation& r = app.reservations[app.resCount - 1];
    showOutput(app, "BOOKING CONFIRMED!" + NL + NL + ticketText(r, f));
    repaintSeatMap(app);

    // Save at once so the booking is not lost
    try {
        saveAllData(app.flights, app.flightCount, app.reservations, app.resCount);
    } catch (const runtime_error& e) {
        showWarning(app, string("The booking was made but could not be saved yet:\n") + e.what() +
                         "\nIt will be saved when you click 'Save and Exit'.");
    }

    // Clear the passenger boxes for the next booking
    SetWindowTextA(app.hSeat, "");
    SetWindowTextA(app.hName, "");
    SetWindowTextA(app.hCnic, "");
    SetWindowTextA(app.hPhone, "");
}

// Button: Cancel a Reservation
void onCancel(AppData& app) {
    string id = getText(app.hResId);
    if (id == "") {
        showWarning(app, "Please type the Reservation ID (like R1001) in the last box.");
        return;
    }
    int index = findReservation(app.reservations, app.resCount, id);
    if (index == -1) {
        showWarning(app, "No reservation found with ID " + id + ".");
        return;
    }

    Reservation& r = app.reservations[index];    // reference to the real reservation
    if (r.status == Status::Cancelled) {
        showWarning(app, "Reservation " + r.id + " is already cancelled.");
        return;
    }

    int flightIndex = findFlightIndex(app.flights, app.flightCount, r.flightNo);
    int row = 0;
    int col = 0;
    if (flightIndex == -1 || !parseSeat(r.seatNo, app.flights[flightIndex], row, col)) {
        showWarning(app, "The flight or seat of this reservation is not valid.");
        return;
    }
    Flight& f = app.flights[flightIndex];        // reference to the real flight

    string question = "Cancel reservation " + r.id + " (" + r.passenger.name +
                      ", flight " + r.flightNo + ", seat " + r.seatNo + ")?";
    if (MessageBoxA(app.hMain, question.c_str(), "Confirm Cancellation",
                    MB_YESNO | MB_ICONQUESTION) != IDYES) {
        showOutput(app, "Cancellation stopped. The reservation is unchanged.");
        return;
    }

    makeCancellation(f, r, row, col);
    app.shownFlight = flightIndex;
    repaintSeatMap(app);
    showOutput(app, "RESERVATION CANCELLED" + NL + NL + ticketText(r, f) + NL +
                    "Seat " + r.seatNo + " on flight " + f.flightNo + " is available again.");

    try {
        saveAllData(app.flights, app.flightCount, app.reservations, app.resCount);
    } catch (const runtime_error& e) {
        showWarning(app, string("The change was made but could not be saved yet:\n") + e.what() +
                         "\nIt will be saved when you click 'Save and Exit'.");
    }
}

// Button: View All Reservations
void onViewReservations(AppData& app) {
    if (app.resCount == 0) {
        showOutput(app, "There are no reservations yet.");
        return;
    }
    showOutput(app, reservationsTable(app.reservations, app.resCount));
}

// Button: View Passenger Ticket
void onViewTicket(AppData& app) {
    string id = getText(app.hResId);
    if (id == "") {
        showWarning(app, "Please type the Reservation ID (like R1001) in the last box.");
        return;
    }
    int index = findReservation(app.reservations, app.resCount, id);
    if (index == -1) {
        showWarning(app, "No reservation found with ID " + id + ".");
        return;
    }
    int flightIndex = findFlightIndex(app.flights, app.flightCount, app.reservations[index].flightNo);
    if (flightIndex == -1) {
        showWarning(app, "The flight of this reservation was not found.");
        return;
    }
    showOutput(app, ticketText(app.reservations[index], app.flights[flightIndex]));
}

// Button: Statistics
void onStatistics(AppData& app) {
    showOutput(app, statisticsText(app.flights, app.flightCount, app.reservations, app.resCount));
}

// Buttons: Flights by Time / Flights by Fare (a sorted COPY is shown)
void onSortFlights(AppData& app, SortBy key) {
    Flight temp[MAX_FLIGHTS];
    for (int i = 0; i < app.flightCount; i++) {
        temp[i] = app.flights[i];
    }
    sortFlights(temp, app.flightCount, key);
    string heading = (key == SortBy::Time) ? "(sorted by departure time)" : "(sorted by fare)";
    showOutput(app, flightsTable(temp, app.flightCount) + NL + heading);
}

// Button: Reservations by Name (a sorted COPY is shown)
void onSortReservations(AppData& app) {
    if (app.resCount == 0) {
        showOutput(app, "There are no reservations yet.");
        return;
    }
    Reservation temp[MAX_RES];
    for (int i = 0; i < app.resCount; i++) {
        temp[i] = app.reservations[i];
    }
    sortReservations(temp, app.resCount, SortBy::Name);
    showOutput(app, reservationsTable(temp, app.resCount) + NL + "(sorted by passenger name)");
}

// Button: Clear Fields
void onClearFields(AppData& app) {
    SetWindowTextA(app.hFlightNo, "");
    SetWindowTextA(app.hSeat, "");
    SetWindowTextA(app.hName, "");
    SetWindowTextA(app.hCnic, "");
    SetWindowTextA(app.hPhone, "");
    SetWindowTextA(app.hResId, "");
    SetFocus(app.hFlightNo);
}

// Save everything to the files. Returns true if it worked (Requirements 9 and 10).
bool saveEverything(AppData& app) {
    try {
        saveAllData(app.flights, app.flightCount, app.reservations, app.resCount);
        writeLog("Data saved. Program closed.");
        return true;
    } catch (const runtime_error& e) {
        MessageBoxA(app.hMain, (string("Data could not be saved:\n") + e.what()).c_str(),
                    APP_TITLE.c_str(), MB_OK | MB_ICONERROR);
        return false;
    }
}


// ===========================================================================
//  THE WINDOW FUNCTION: Windows calls this whenever something happens
//  (a button click, the window needs drawing, the mouse is clicked ...)
// ===========================================================================
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppData* app = (AppData*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);

    if (app == NULL && msg != WM_CREATE) {
        return DefWindowProcA(hwnd, msg, wParam, lParam);   // too early, let Windows handle it
    }

    switch (msg) {
        case WM_CREATE: {
            // Remember the pointer to our data, then build the controls
            CREATESTRUCTA* info = (CREATESTRUCTA*)lParam;
            app = (AppData*)info->lpCreateParams;
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)app);
            app->hMain = hwnd;
            createControls(hwnd, *app);
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);

            // When the seat text changes, redraw the map (to show the chosen seat in blue)
            if (id == ID_EDIT_SEAT && code == EN_CHANGE) {
                repaintSeatMap(*app);
                return 0;
            }
            if (code != BN_CLICKED) {
                break;                     // not a button click
            }

            // The "menu": one case for every button (Requirement 1: switch)
            switch (id) {
                case ID_BTN_FLIGHTS:     onDisplayFlights(*app);               break;
                case ID_BTN_SEARCH_NO:   onSearchNumber(*app);                 break;
                case ID_BTN_SEARCH_DEST: onSearchDestination(*app);            break;
                case ID_BTN_SHOWMAP:     onShowSeatMap(*app);                  break;
                case ID_BTN_BOOK:        onBook(*app);                         break;
                case ID_BTN_CANCEL:      onCancel(*app);                       break;
                case ID_BTN_RESERV:      onViewReservations(*app);             break;
                case ID_BTN_TICKET:      onViewTicket(*app);                   break;
                case ID_BTN_STATS:       onStatistics(*app);                   break;
                case ID_BTN_SORT_TIME:   onSortFlights(*app, SortBy::Time);    break;
                case ID_BTN_SORT_FARE:   onSortFlights(*app, SortBy::Fare);    break;
                case ID_BTN_SORT_NAME:   onSortReservations(*app);             break;
                case ID_BTN_CLEAR:       onClearFields(*app);                  break;
                case ID_BTN_SAVE_EXIT:
                    if (saveEverything(*app)) {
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
            paintSeatMap(dc, *app);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_LBUTTONDOWN: {
            // The user clicked inside the window: was it on a seat?
            int row = 0;
            int col = 0;
            if (seatAtPoint(*app, (short)LOWORD(lParam), (short)HIWORD(lParam), row, col)) {
                const Flight& f = app->flights[app->shownFlight];
                if (f.seats[row][col] == 'X') {
                    showWarning(*app, "Seat " + makeSeatName(row, col) + " is already booked.");
                } else {
                    SetWindowTextA(app->hSeat, makeSeatName(row, col).c_str());
                }
            }
            return 0;
        }

        case WM_CLOSE:
            saveEverything(*app);          // closing with the X button also saves
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}


// ===========================================================================
//  WinMain: where the program starts (like main in the console version)
// ===========================================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // All data lives here (no global variables)
    AppData app;
    app.flights = NULL;                    // dynamic array (Requirement 8)
    app.flightCount = 0;
    app.resCount = 0;
    app.nextId = FIRST_ID;
    app.shownFlight = -1;
    app.hMain = NULL;
    app.hFlightNo = app.hSeat = app.hName = app.hCnic = app.hPhone = app.hResId = NULL;
    app.hOutput = NULL;
    app.uiFont = app.titleFont = app.monoFont = NULL;

    // Load everything from the files (Requirements 9 and 10)
    try {
        app.flights = loadFlights(FLIGHTS_FILE, app.flightCount);
        loadSeats(SEATS_FILE, app.flights, app.flightCount);
        loadReservations(RESERVATIONS_FILE, app.reservations, app.resCount, app.nextId);
        checkSeatsMatch(app.flights, app.flightCount, app.reservations, app.resCount);
    } catch (const runtime_error& e) {
        MessageBoxA(NULL, (string("Problem with the data files:\n\n") + e.what() +
                           "\n\nThe program cannot start.").c_str(),
                    APP_TITLE.c_str(), MB_OK | MB_ICONERROR);
        delete[] app.flights;              // free memory if it was created
        return 1;
    }

    // Describe and register the window type
    WNDCLASSA wc;
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WindowProc;
    wc.cbClsExtra    = 0;
    wc.cbWndExtra    = 0;
    wc.hInstance     = hInstance;
    wc.hIcon         = LoadIconA(NULL, (LPCSTR)IDI_APPLICATION);
    wc.hCursor       = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszMenuName  = NULL;
    wc.lpszClassName = "AirlineWindow";
    if (!RegisterClassA(&wc)) {
        MessageBoxA(NULL, "Could not create the window class.", APP_TITLE.c_str(), MB_OK | MB_ICONERROR);
        delete[] app.flights;
        return 1;
    }

    // Make a window whose inside area is WIN_W x WIN_H (not resizable)
    DWORD style = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX;
    RECT size = { 0, 0, WIN_W, WIN_H };
    AdjustWindowRect(&size, style, FALSE);
    HWND window = CreateWindowExA(0, "AirlineWindow", "Airline Reservation and Management System",
                                  style, CW_USEDEFAULT, CW_USEDEFAULT,
                                  size.right - size.left, size.bottom - size.top,
                                  NULL, NULL, hInstance, &app);   // &app goes to WM_CREATE
    if (window == NULL) {
        MessageBoxA(NULL, "Could not create the window.", APP_TITLE.c_str(), MB_OK | MB_ICONERROR);
        delete[] app.flights;
        return 1;
    }
    ShowWindow(window, nCmdShow);
    UpdateWindow(window);

    // The message loop: keeps the window alive until it is closed
    MSG message;
    BOOL gotMessage;
    do {
        gotMessage = GetMessageA(&message, NULL, 0, 0);
        if (gotMessage > 0) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
    } while (gotMessage > 0);

    // Clean up: free the dynamic memory and the fonts
    delete[] app.flights;
    app.flights = NULL;
    DeleteObject(app.uiFont);
    DeleteObject(app.titleFont);
    DeleteObject(app.monoFont);
    return 0;
}