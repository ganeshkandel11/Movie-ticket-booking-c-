#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <string>
#include <limits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cctype>

using namespace std;

#ifdef _WIN32
    #include <conio.h>
#else
    #include <unistd.h>
    #include <termios.h>
#endif

/* ==================== CONSTANTS ==================== */
const int MAX_SEATS = 10;
const int MAX_CUSTOMERS = 100;
const int MAX_NAME_LEN = 50;
const int MAX_MOVIES = 500;
const int MAX_MOVIE_INFO = 200;
const int FIRST_MOVIE_ID = 101;
const char* const MOVIE_INFO_FILE = "MovieInfo.txt";            // Readable in Notepad
const int MAX_BOOKINGS = 1000;
const int MAX_SHOWS = 5;
const int MAX_DAYS = 30;
const char* const FILE_NAME = "Movies.txt";                     // Readable in Notepad
const char* const TICKET_FILE = "Tickets.txt";                 // Readable in Notepad
const char* const HISTORY_FILE = "Booking_History.txt";
const int MAX_LOGIN_ATTEMPTS = 3;

/* ==================== LOGIN CREDENTIALS ==================== */
/* Admin Panel Credentials */
const char* const ADMIN_USERNAME = "admin";
const char* const ADMIN_PASSWORD = "Admin@123";

/* User Panel Credentials */
const char* const USER_USERNAME = "user";
const char* const USER_PASSWORD = "User@123";

/* ==================== SHOW TIME CONSTANTS ==================== */
/* Show start times in minutes from midnight */
const int SHOW1_START = 540;   /* 09:00 AM = 9 * 60 */
const int SHOW2_START = 720;   /* 12:00 PM = 12 * 60 */
const int SHOW3_START = 900;   /* 03:00 PM = 15 * 60 */
const int SHOW4_START = 1080;  /* 06:00 PM = 18 * 60 */
const int SHOW5_START = 1260;  /* 09:00 PM = 21 * 60 */
const int BOOKING_CUTOFF_MINUTES = 15;  /* Minutes before show start to stop booking */
const int CANCEL_CUTOFF_MINUTES = 60;                  // Ticket can be canceled until 1 hour before the show
const int BASIC_LAST_ROW = 3;                          // Rows 1-3  = Basic
const int MID_LAST_ROW = 7;                            // Rows 4-7  = Mid, rows 8-10 = Special

/* ==================== STRUCTURES ==================== */

struct Movie {
    int seat[MAX_SEATS][MAX_SEATS];          // 0=available, 1=booked
    char customername[MAX_CUSTOMERS][MAX_NAME_LEN];
    int basic;                                // Number of basic seats booked
    int mid;                                  // Number of mid seats booked
    int special;                              // Number of special seats booked
    int moviestatus;                          // 1=active, 0=deleted
    int moviecode;
    int year, month, day;                     // Show date
    int show;                                 // Show number (1-5)
    float priceBasic;
    float priceMid;
    float priceSpecial;
    int totalSeats;
    int bookedSeats;
    int duration;                             // Movie duration in minutes
    char genre[30];                           // Movie genre
    char moviename[MAX_NAME_LEN];
    int showID;                               // Unique ID for each show
};

/* Movie details (separate from shows). One Movie ID can have many shows */
struct MovieInfo {
    int moviecode;
    char moviename[MAX_NAME_LEN];
    char genre[30];
    int duration;                             // minutes
    float priceBasic;
    float priceMid;
    float priceSpecial;
};

/* A schedule = when a movie is shown (asked from the admin when adding shows) */
struct Schedule {
    int year, month, day;                     // start date
    int totalDays;                            // how many days the movie runs
    int days[7];                              // weekdays: 1 = show on this day (0 = Sunday ... 6 = Saturday)
    int shows[MAX_SHOWS];                     // show times: 1 = selected
};

struct Booking {
    int bookingID;
    int transactionID;                        // Groups tickets bought together in one visit
    int movieCode;
    int show;
    int showID;                               // Unique show ID
    char customerName[MAX_NAME_LEN];
    char contact[20];                         // Customer contact number
    int seatRow;
    int seatCol;
    int seatType;                             // 1=Basic, 2=Mid, 3=Special
    float price;
    char bookingDate[30];                     // When booking was made
    char showDate[20];                        // Date of the show
    char showTime[20];                        // Show time string
    char movieName[MAX_NAME_LEN];             // Movie name at time of booking
    int isCanceled;                           // 0=active, 1=canceled
};

/* ==================== FUNCTION PROTOTYPES ==================== */

/* Menu Functions */
void displayMainMenu(void);
void displayAdminMenu(void);
void displayUserMenu(void);

/* Authentication Functions */
void getHiddenInput(char *buffer, int maxLen);
int adminLogin(void);
int userLogin(void);

/* Date & Time Functions */
void getCurrentDate(char *dateStr);
void getCurrentDateTime(char *dateTimeStr);
int isDateValid(int year, int month, int day);
int isDateInPast(int year, int month, int day);
int isDateToday(int year, int month, int day);
int getShowStartMinutes(int show);
int isBookingAllowed(Movie *m);
char* getBookingBlockReason(Movie *m, char *buffer, int bufferSize);
void getShortStatus(Movie *m, char *out);
void displayAvailableDates(void);
void getDateFromUser(int *year, int *month, int *day);

/* Show Management */
void displayShowTimings(void);
void getShowTime(int show, char *timeStr);
const char* getShowName(int show);
int generateShowID(int movieCode, int year, int month, int day, int show);
int isShowDuplicate(int movieCode, int year, int month, int day, int show, Movie movies[], int count);
void displayMovieShows(Movie movies[], int count, int movieCode);

/* Movie Management */
void addNewMovie(void);
void displayAllMovies(void);
void updateMovie(void);
void deleteMovie(void);
void deleteWholeMovie(void);
void displayMovieDetails(Movie *m);
void displayMovieSchedule(void);
void displayMoviesByDate(void);

/* Ticket Booking */
void bookTicket(void);
void cancelTicket(void);
void displayBookingHistory(void);
void displayMyBookings(void);
void displaySeatLayout(Movie *m);
int getSeatType(int row);
float getSeatPrice(Movie *m, int row);
const char* getSeatTypeName(int seatType);
int isCancelAllowed(int year, int month, int day, int show);
void getCancelDeadline(int show, char *buffer);

/* File Operations */
int ensureMovieFileHeader(void);
int ensureBookingFileHeader(void);
void loadMovies(Movie movies[], int *count);
void saveMovies(Movie movies[], int count);
void loadBookings(Booking bookings[], int *count);
void loadAllBookings(Booking bookings[], int *count);
void saveBooking(Booking *b);
void exportHistory(void);
void updateBookingFile(Booking bookings[], int count);

/* Utility Functions */
void initializeMovie(Movie *m);
void inputMovieCode(Movie *m);
void readContact(char *contact);
int ensureMovieInfoFile(void);
int displayMoviesWithShows(void);
void loadMovieInfo(MovieInfo list[], int *count);
void saveMovieInfo(MovieInfo list[], int count);
int findMovieInfo(MovieInfo list[], int count, int movieCode);
void syncMovieInfo(void);
int getNextMovieCode(void);
void registerMovie(Movie *m);
void applyMovieDetailChanges(Movie movies[], int count, Movie *edited);
int findShowClash(int year, int month, int day, int show, Movie movies[], int count, int skipIndex);
void inputMovieData(Movie *m);
void inputChoices(const char *prompt, int max, int selected[]);
void inputStartDate(Schedule *s);
void inputRunDays(Schedule *s);
void inputWeekdays(Schedule *s);
void inputShowTimes(Schedule *s);
int addShowsFlow(Movie *base, bool isNewMovie);
int isMovieCodeDuplicate(int movieCode);
int getMovieIndex(int movieCode, Movie movies[], int count);
int getNextBookingID(void);
void generateBookingID(Booking *b);
void clearScreen(void);
void pressAnyKey(void);
int getValidInt(int min, int max);
float getValidFloat(float min, float max);
void displayHeader(const char *title);
void flushLine(void);
void readText(char *buffer, int size);

/* ==================== IMPLEMENTATION ==================== */

/* ---------- DATE & TIME FUNCTIONS ---------- */

void getCurrentDate(char *dateStr) {
    time_t t = time(NULL);
    struct tm *now = localtime(&t);
    { ostringstream ss; ss << setfill('0') << right << setw(4) << (now->tm_year + 1900) << setfill(' ')
         << "-" << setfill('0') << right << setw(2) << (now->tm_mon + 1) << setfill(' ')
         << "-" << setfill('0') << right << setw(2) << now->tm_mday << setfill(' '); strcpy(dateStr, ss.str().c_str()); }
}

void getCurrentDateTime(char *dateTimeStr) {
    time_t t = time(NULL);
    struct tm *now = localtime(&t);
    { ostringstream ss; ss << setfill('0') << right << setw(4) << (now->tm_year + 1900) << setfill(' ')
         << "-" << setfill('0') << right << setw(2) << (now->tm_mon + 1) << setfill(' ')
         << "-" << setfill('0') << right << setw(2) << now->tm_mday << setfill(' ') << " "
         << setfill('0') << right << setw(2) << now->tm_hour << setfill(' ') << ":"
         << setfill('0') << right << setw(2) << now->tm_min << setfill(' ') << ":"
         << setfill('0') << right << setw(2) << now->tm_sec << setfill(' '); strcpy(dateTimeStr, ss.str().c_str()); }
}

int isDateValid(int year, int month, int day) {
    if (year < 2024 || month < 1 || month > 12 || day < 1) return 0;
    
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    
    // Check for leap year
    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
        daysInMonth[1] = 29;
    }
    
    return day <= daysInMonth[month - 1];
}

int isDateInPast(int year, int month, int day) {
    time_t t = time(NULL);
    struct tm *now = localtime(&t);
    
    if (year < now->tm_year + 1900) return 1;
    if (year > now->tm_year + 1900) return 0;
    if (month < now->tm_mon + 1) return 1;
    if (month > now->tm_mon + 1) return 0;
    return day < now->tm_mday;
}

int isDateToday(int year, int month, int day) {
    time_t t = time(NULL);
    struct tm *now = localtime(&t);
    return (year == now->tm_year + 1900 && 
            month == now->tm_mon + 1 && 
            day == now->tm_mday);
}

int getShowStartMinutes(int show) {
    switch(show) {
        case 1: return SHOW1_START;
        case 2: return SHOW2_START;
        case 3: return SHOW3_START;
        case 4: return SHOW4_START;
        case 5: return SHOW5_START;
        default: return -1;
    }
}

int isBookingAllowed(Movie *m) {
    if (m == NULL) return 0;
    
    // Check if show date is in the past
    if (isDateInPast(m->year, m->month, m->day)) {
        return 0;
    }
    
    // If show is today, check time
    if (isDateToday(m->year, m->month, m->day)) {
        time_t t = time(NULL);
        struct tm *now = localtime(&t);
        int currentMinutes = now->tm_hour * 60 + now->tm_min;
        int showStartMinutes = getShowStartMinutes(m->show);
        
        // Show hasn't started yet - booking allowed
        if (currentMinutes < showStartMinutes - BOOKING_CUTOFF_MINUTES) {
            return 1;
        }
        // Within cutoff period or show has started - booking not allowed
        return 0;
    }
    
    // Future date - booking allowed
    return 1;
}

// Short status text for the schedule tables ("Available", "Closes in 12 min", ...)
void getShortStatus(Movie *m, char *out) {
    char reason[80];
    int minutes;
    
    if (isBookingAllowed(m)) {
        strcpy(out, "Available");
        return;
    }
    
    getBookingBlockReason(m, reason, sizeof(reason));
    if (strstr(reason, "already passed")) {
        strcpy(out, "Show passed");
    } else if (strstr(reason, "already started")) {
        strcpy(out, "Show started");
    } else if (strstr(reason, "Booking closed")) {
        strcpy(out, "Booking closed");
    } else if (strncmp(reason, "Booking closes in", 17) == 0) {
        minutes = atoi(reason + 17);
        { ostringstream ss; ss << "Closes in " << minutes << " min"; strcpy(out, ss.str().c_str()); }
    } else {
        strcpy(out, "Unavailable");
    }
}

char* getBookingBlockReason(Movie *m, char *buffer, int bufferSize) {
    if (m == NULL) {
        { ostringstream ss; ss << "Invalid movie data"; strncpy(buffer, ss.str().c_str(), bufferSize - 1); buffer[bufferSize - 1] = '\0'; }
        return buffer;
    }
    
    if (isDateInPast(m->year, m->month, m->day)) {
        { ostringstream ss; ss << "This show has already passed (Date: " << setfill('0') << right << setw(4)
             << m->year << setfill(' ') << "-" << setfill('0') << right << setw(2) << m->month
             << setfill(' ') << "-" << setfill('0') << right << setw(2) << m->day
             << setfill(' ') << ")"; strncpy(buffer, ss.str().c_str(), bufferSize - 1); buffer[bufferSize - 1] = '\0'; }
        return buffer;
    }
    
    if (isDateToday(m->year, m->month, m->day)) {
        time_t t = time(NULL);
        struct tm *now = localtime(&t);
        int currentMinutes = now->tm_hour * 60 + now->tm_min;
        int showStartMinutes = getShowStartMinutes(m->show);
        char timeStr[20];
        getShowTime(m->show, timeStr);
        
        if (currentMinutes >= showStartMinutes) {
            { ostringstream ss; ss << "Show has already started at " << timeStr; strncpy(buffer, ss.str().c_str(), bufferSize - 1); buffer[bufferSize - 1] = '\0'; }
            return buffer;
        }
        
        if (currentMinutes >= showStartMinutes - BOOKING_CUTOFF_MINUTES) {
            int minutesLeft = (showStartMinutes - BOOKING_CUTOFF_MINUTES) - currentMinutes;
            if (minutesLeft <= 0) {
                { ostringstream ss; ss << "Booking closed. Show starts at " << timeStr << " (cutoff "
                     << BOOKING_CUTOFF_MINUTES << " min before)"; strncpy(buffer, ss.str().c_str(), bufferSize - 1); buffer[bufferSize - 1] = '\0'; }
            } else {
                { ostringstream ss; ss << "Booking closes in " << minutesLeft << " minutes. Show starts at " << timeStr; strncpy(buffer, ss.str().c_str(), bufferSize - 1); buffer[bufferSize - 1] = '\0'; }
            }
            return buffer;
        }
    }
    
    { ostringstream ss; ss << "Booking allowed"; strncpy(buffer, ss.str().c_str(), bufferSize - 1); buffer[bufferSize - 1] = '\0'; }
    return buffer;
}

void displayAvailableDates(void) {
    cout << "\n";
    cout << "+-----------------------------------------------+\n";
    cout << "| AVAILABLE SHOW DATES                          |\n";
    cout << "+------------+------------+---------------------+\n";
    
    time_t t = time(NULL);
    struct tm *now = localtime(&t);
    int currentYear = now->tm_year + 1900;
    int currentMonth = now->tm_mon + 1;
    int currentDay = now->tm_mday;
    
    cout << "| Date       | Day        | Status              |\n";
    cout << "+------------+------------+---------------------+\n";
    
    // Show next 7 days
    int i;
    for (i = 0; i < 7; i++) {
        int year = currentYear;
        int month = currentMonth;
        int day = currentDay + i;
        
        // Adjust month/year if needed
        while (day > 31) {
            day -= 31;
            month++;
            if (month > 12) {
                month = 1;
                year++;
            }
        }
        
        // Get day of week
        struct tm date;
        memset(&date, 0, sizeof(date));
        date.tm_year = year - 1900;
        date.tm_mon = month - 1;
        date.tm_mday = day;
        mktime(&date);
        
        const char *days[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
        
        cout << "| " << setfill('0') << right << setw(4) << year << setfill(' ') << "-"
             << setfill('0') << right << setw(2) << month << setfill(' ') << "-"
             << setfill('0') << right << setw(2) << day << setfill(' ') << " | " << left
             << setw(10) << days[date.tm_wday] << " | " << left << setw(19) << "Available"
             << " |\n";
    }
    cout << "+------------+------------+---------------------+\n";
}

void getDateFromUser(int *year, int *month, int *day) {
    cout << "\nEnter Show Date:\n";
    cout << "Year (YYYY): ";
    while (!(cin >> *year) || *year < 2024) {
        cout << "Invalid year! Enter a valid year (>= 2024): ";
        flushLine();
    }
    
    cout << "Month (1-12): ";
    *month = getValidInt(1, 12);
    
    cout << "Day (1-31): ";
    *day = getValidInt(1, 31);
    
    while (!isDateValid(*year, *month, *day)) {
        cout << "Invalid date! Please enter a valid date.\n";
        cout << "Year (YYYY): ";
        while (!(cin >> *year) || *year < 2024) {
            cout << "Invalid year! Enter a valid year (>= 2024): ";
            flushLine();
        }
        cout << "Month (1-12): ";
        *month = getValidInt(1, 12);
        cout << "Day (1-31): ";
        *day = getValidInt(1, 31);
    }
}

/* ---------- SHOW MANAGEMENT FUNCTIONS ---------- */

const char* getShowName(int show) {
    switch(show) {
        case 1: return "Morning Show";
        case 2: return "Matinee Show";
        case 3: return "Afternoon Show";
        case 4: return "Evening Show";
        case 5: return "Night Show";
        default: return "Unknown Show";
    }
}

void getShowTime(int show, char *timeStr) {
    switch(show) {
        case 1: strcpy(timeStr, "09:00 AM"); break;
        case 2: strcpy(timeStr, "12:00 PM"); break;
        case 3: strcpy(timeStr, "03:00 PM"); break;
        case 4: strcpy(timeStr, "06:00 PM"); break;
        case 5: strcpy(timeStr, "09:00 PM"); break;
        default: strcpy(timeStr, "Unknown");
    }
}

int generateShowID(int movieCode, int year, int month, int day, int show) {
    (void)movieCode;   // the show is identified by date + time
    return ((year % 100) * 10000 + month * 100 + day) * 10 + show;
}

int isShowDuplicate(int movieCode, int year, int month, int day, int show, Movie movies[], int count) {
    (void)movieCode;   // two shows can never share the same date and time, whatever the movie
    int i;
    for (i = 0; i < count; i++) {
        if (movies[i].year == year &&
            movies[i].month == month &&
            movies[i].day == day &&
            movies[i].show == show &&
            movies[i].moviestatus == 1) {
            return 1;
        }
    }
    return 0;
}

void displayShowTimings(void) {
    cout << "\n";
    cout << "+----------------------------------------------+\n";
    cout << "| SHOW TIMINGS                                 |\n";
    cout << "+----+---------------------+-------------------+\n";
    cout << "| #  | Show Name           | Time              |\n";
    cout << "+----+---------------------+-------------------+\n";
    int i;
    for (i = 1; i <= MAX_SHOWS; i++) {
        char timeStr[20];
        getShowTime(i, timeStr);
        cout << "| " << left << setw(2) << i << " | " << left << setw(19)
             << string(getShowName(i)).substr(0, 19) << " | " << left << setw(17) << timeStr
             << " |\n";
    }
    cout << "+----+---------------------+-------------------+\n";
}

void displayMovieShows(Movie movies[], int count, int movieCode) {
    int found = 0;
    cout << "\n+----+---------------------+----------------+------------+------------+-----------+-----------------+\n";
    cout << "| #  | Movie Name          | Show           | Time       | Date       | Available | Status          |\n";
    cout << "+----+---------------------+----------------+------------+------------+-----------+-----------------+\n";
    
    int i;
    for (i = 0; i < count; i++) {
        if (movies[i].moviecode == movieCode && movies[i].moviestatus == 1) {
            char timeStr[20];
            char dateStr[20];
            char status[20];
            getShowTime(movies[i].show, timeStr);
            { ostringstream ss; ss << setfill('0') << right << setw(4) << movies[i].year << setfill(' ') << "-"
                 << setfill('0') << right << setw(2) << movies[i].month << setfill(' ') << "-"
                 << setfill('0') << right << setw(2) << movies[i].day << setfill(' '); strcpy(dateStr, ss.str().c_str()); }
            
            if (isBookingAllowed(&movies[i])) {
                strcpy(status, "Available");
            } else {
                strcpy(status, "Closed");
            }
            
            cout << "| " << left << setw(2) << (found + 1) << " | " << left << setw(19)
                 << string(movies[i].moviename).substr(0, 19) << " | " << left << setw(14)
                 << getShowName(movies[i].show) << " | " << left << setw(10) << timeStr << " | "
                 << left << setw(10) << dateStr << " | " << left << setw(9)
                 << (movies[i].totalSeats - movies[i].bookedSeats) << " | " << left << setw(15)
                 << status << " |\n";
            found++;
        }
    }
    
    if (found == 0) {
        cout << "| No shows found for this movie.                                                                    |\n";
    }
    cout << "+----+---------------------+----------------+------------+------------+-----------+-----------------+\n";
}

/* ---------- UTILITY FUNCTIONS ---------- */

void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Discards the rest of the current input line
void flushLine(void) {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Reads text that may contain spaces. The Enter key is left unread
void readText(char *buffer, int size) {
    cin >> ws;
    cin.get(buffer, size);
    while (cin.peek() != '\n' && cin.peek() != EOF) cin.get();
}

void pressAnyKey(void) {
    cout << "\nPress Enter to continue...";
    flushLine();
    cin.get();
}

int getValidInt(int min, int max) {
    string line;
    
    while (true) {
        if (getline(cin, line)) {
            istringstream in(line);
            int value;
            if (in >> value) {
                if (value >= min && value <= max) {
                    return value;
                }
            }
        }
        cout << "Invalid input! Please enter between " << min << " and " << max << ": ";
    }
}

float getValidFloat(float min, float max) {
    string line;
    
    while (true) {
        if (getline(cin, line)) {
            istringstream in(line);
            float value;
            if (in >> value) {
                if (value >= min && value <= max) {
                    return value;
                }
            }
        }
        cout << "Invalid input! Please enter between " << fixed << setprecision(2) << min
             << " and " << max << ": ";
    }
}

void displayHeader(const char *title) {
    cout << "\n";
    cout << "+----------------------------------------------------+\n";
    cout << "| " << left << setw(50) << title << " |\n";
    cout << "+----------------------------------------------------+\n";
    cout << "\n";
}

/* ---------- AUTHENTICATION FUNCTIONS ---------- */

void getHiddenInput(char *buffer, int maxLen) {
    int i = 0;
    int ch;

#ifdef _WIN32
    while (1) {
        ch = _getch();
        if (ch == '\r' || ch == '\n') {
            break;
        } else if (ch == '\b') {
            if (i > 0) {
                i--;
                cout << "\b \b";
            }
        } else if (i < maxLen - 1 && ch >= 32 && ch <= 126) {
            buffer[i++] = (char)ch;
            cout << "*";
        }
    }
#else
    struct termios oldAttr, newAttr;
    tcgetattr(STDIN_FILENO, &oldAttr);
    newAttr = oldAttr;
    newAttr.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newAttr);

    while (1) {
        ch = cin.get();
        if (ch == '\n' || ch == '\r' || ch == EOF) {
            break;
        } else if (ch == 127 || ch == '\b') {
            if (i > 0) {
                i--;
                cout << "\b \b";
                cout.flush();
            }
        } else if (i < maxLen - 1 && ch >= 32 && ch <= 126) {
            buffer[i++] = (char)ch;
            cout << "*";
            cout.flush();
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldAttr);
#endif

    buffer[i] = '\0';
    cout << "\n";
}

int adminLogin(void) {
    char username[MAX_NAME_LEN];
    char password[MAX_NAME_LEN];
    int attempts = MAX_LOGIN_ATTEMPTS;

    while (attempts > 0) {
        clearScreen();
        displayHeader("ADMIN PANEL LOGIN");

        cout << "Username: ";
        if ((readText(username, 50), !cin)) {
            flushLine();
            continue;
        }
        flushLine();

        cout << "Password: ";
        getHiddenInput(password, MAX_NAME_LEN);

        if (strcmp(username, ADMIN_USERNAME) == 0 && strcmp(password, ADMIN_PASSWORD) == 0) {
            cout << "\nLogin successful! Welcome, Admin.\n";
            pressAnyKey();
            return 1;
        }

        attempts--;
        cout << "\nInvalid username or password! Attempts remaining: " << attempts << "\n";
        pressAnyKey();
    }

    cout << "\nToo many failed attempts. Access denied.\n";
    pressAnyKey();
    return 0;
}

int userLogin(void) {
    char username[MAX_NAME_LEN];
    char password[MAX_NAME_LEN];
    int attempts = MAX_LOGIN_ATTEMPTS;

    while (attempts > 0) {
        clearScreen();
        displayHeader("USER PANEL LOGIN");

        cout << "Username: ";
        if ((readText(username, 50), !cin)) {
            flushLine();
            continue;
        }
        flushLine();

        cout << "Password: ";
        getHiddenInput(password, MAX_NAME_LEN);

        if (strcmp(username, USER_USERNAME) == 0 && strcmp(password, USER_PASSWORD) == 0) {
            cout << "\nLogin successful! Welcome.\n";
            pressAnyKey();
            return 1;
        }

        attempts--;
        cout << "\nInvalid username or password! Attempts remaining: " << attempts << "\n";
        pressAnyKey();
    }

    cout << "\nToo many failed attempts. Access denied.\n";
    pressAnyKey();
    return 0;
}

/* ---------- FILE OPERATIONS ---------- */

/* ---------- TEXT FILE HELPERS ---------- */

// Replaces "|" with "/" so the file columns stay correct
string cleanText(const char *text) {
    string result = text;
    for (int i = 0; i < (int)result.size(); i++) {
        if (result[i] == '|' || result[i] == '\n' || result[i] == '\r') {
            result[i] = '/';
        }
    }
    return result;
}

// Splits a line at '|'. Returns true if there are exactly n parts
bool splitFields(const string &line, int n, string fields[]) {
    int count = 0;
    int start = 0;
    
    while (count < 20) {
        int pos = (int)line.find('|', start);
        if (pos == -1) {
            fields[count++] = line.substr(start);
            break;
        }
        fields[count++] = line.substr(start, pos - start);
        start = pos + 1;
    }
    return count == n;
}

void copyText(char *destination, const string &source, int size) {
    strncpy(destination, source.c_str(), size - 1);
    destination[size - 1] = '\0';
}

// Reads year, month and day from "2030-05-10"
bool parseDate(const string &text, int &year, int &month, int &day) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') return false;
    year = atoi(text.substr(0, 4).c_str());
    month = atoi(text.substr(5, 2).c_str());
    day = atoi(text.substr(8, 2).c_str());
    return true;
}

/* ---------- MOVIE FILE (Movies.txt: one show per line) ---------- */

const int MOVIE_FIELDS = 17;

void writeMovieHeader(ofstream &fp) {
    fp << "# SHOWS - one show per line, fields separated by |\n";
    fp << "# ShowID|MovieID|Movie|Genre|Minutes|Date|ShowNo|PriceBasic|PriceMid|PriceSpecial|TotalSeats|BookedSeats|BasicBooked|MidBooked|SpecialBooked|Status|Seats (1 group per row, 0=free 1=booked)\n";
}

bool writeMovieLine(ofstream &fp, const Movie &m) {
    string seats = "";
    for (int r = 0; r < MAX_SEATS; r++) {
        for (int c = 0; c < MAX_SEATS; c++) {
            if (m.seat[r][c] == 1) seats += '1';
            else seats += '0';
        }
        if (r < MAX_SEATS - 1) seats += ',';
    }
    
    fp << m.showID << '|' << m.moviecode << '|' << cleanText(m.moviename) << '|'
       << cleanText(m.genre) << '|' << m.duration << '|'
       << setfill('0') << setw(4) << m.year << '-' << setw(2) << m.month << '-'
       << setw(2) << m.day << setfill(' ') << '|' << m.show << '|'
       << fixed << setprecision(2) << m.priceBasic << '|' << m.priceMid << '|'
       << m.priceSpecial << '|' << m.totalSeats << '|' << m.bookedSeats << '|'
       << m.basic << '|' << m.mid << '|' << m.special << '|';
    
    if (m.moviestatus == 1) fp << "Active";
    else fp << "Deleted";
    
    fp << '|' << seats << '\n';
    return fp.good();
}

bool parseMovieLine(string line, Movie &m) {
    string f[20];
    
    line.erase(line.find_last_not_of("\r\n") + 1);
    if (line.empty() || line[0] == '#') return false;
    if (!splitFields(line, MOVIE_FIELDS, f)) return false;
    
    memset(&m, 0, sizeof(Movie));
    m.showID = atoi(f[0].c_str());
    m.moviecode = atoi(f[1].c_str());
    copyText(m.moviename, f[2], MAX_NAME_LEN);
    copyText(m.genre, f[3], 30);
    m.duration = atoi(f[4].c_str());
    if (!parseDate(f[5], m.year, m.month, m.day)) return false;
    m.show = atoi(f[6].c_str());
    m.priceBasic = (float)atof(f[7].c_str());
    m.priceMid = (float)atof(f[8].c_str());
    m.priceSpecial = (float)atof(f[9].c_str());
    m.totalSeats = atoi(f[10].c_str());
    m.bookedSeats = atoi(f[11].c_str());
    m.basic = atoi(f[12].c_str());
    m.mid = atoi(f[13].c_str());
    m.special = atoi(f[14].c_str());
    if (f[15] == "Active") m.moviestatus = 1;
    else m.moviestatus = 0;
    
    int p = 0;
    int length = (int)f[16].size();
    for (int r = 0; r < MAX_SEATS; r++) {
        for (int c = 0; c < MAX_SEATS; c++) {
            while (p < length && f[16][p] == ',') p++;
            if (p < length && f[16][p] == '1') m.seat[r][c] = 1;
            else m.seat[r][c] = 0;
            if (p < length) p++;
        }
    }
    return true;
}

// Creates Movies.txt (with its heading lines) if it does not exist
int ensureMovieFileHeader(void) {
    ifstream check(FILE_NAME);
    if (check) return 0;
    check.close();
    
    ofstream out(FILE_NAME);
    if (out) writeMovieHeader(out);
    return 0;
}

void loadMovies(Movie movies[], int *count) {
    if (movies == NULL || count == NULL) return;
    
    *count = 0;
    ifstream fp(FILE_NAME);
    if (!fp) return;
    
    string line;
    static Movie m;
    while (*count < MAX_MOVIES && getline(fp, line)) {
        if (parseMovieLine(line, m) && m.moviestatus == 1) {
            movies[*count] = m;
            (*count)++;
        }
    }
}

void saveMovies(Movie movies[], int count) {
    if (movies == NULL) return;
    
    ofstream fp(FILE_NAME);
    if (!fp) {
        cout << "Error: Cannot open file for saving!\n";
        return;
    }
    
    writeMovieHeader(fp);
    for (int i = 0; i < count; i++) {
        if (movies[i].moviestatus == 1) writeMovieLine(fp, movies[i]);
    }
}

/* ---------- TICKET FILE (Tickets.txt: one booking per line) ---------- */

const int TICKET_FIELDS = 16;

void writeTicketHeader(ofstream &fp) {
    fp << "# MOVIE TICKET BOOKINGS - one booking per line, fields separated by |\n";
    fp << "# BookingID|TransactionID|MovieCode|Show|ShowID|Customer|Contact|Row|Col|SeatType|Price|BookedOn|ShowDate|ShowTime|Movie|Status\n";
}

void writeTicketLine(ofstream &fp, const Booking &b) {
    fp << b.bookingID << '|' << b.transactionID << '|' << b.movieCode << '|' << b.show << '|'
       << b.showID << '|' << cleanText(b.customerName) << '|' << cleanText(b.contact) << '|'
       << b.seatRow << '|' << b.seatCol << '|' << b.seatType << '|'
       << fixed << setprecision(2) << b.price << '|' << b.bookingDate << '|' << b.showDate << '|'
       << b.showTime << '|' << cleanText(b.movieName) << '|';
    
    if (b.isCanceled) fp << "Canceled";
    else fp << "Active";
    
    fp << '\n';
}

bool parseTicketLine(string line, Booking &b) {
    string f[20];
    
    line.erase(line.find_last_not_of("\r\n") + 1);
    if (line.empty() || line[0] == '#') return false;
    if (!splitFields(line, TICKET_FIELDS, f)) return false;
    
    memset(&b, 0, sizeof(Booking));
    b.bookingID = atoi(f[0].c_str());
    b.transactionID = atoi(f[1].c_str());
    b.movieCode = atoi(f[2].c_str());
    b.show = atoi(f[3].c_str());
    b.showID = atoi(f[4].c_str());
    copyText(b.customerName, f[5], sizeof(b.customerName));
    copyText(b.contact, f[6], sizeof(b.contact));
    b.seatRow = atoi(f[7].c_str());
    b.seatCol = atoi(f[8].c_str());
    b.seatType = atoi(f[9].c_str());
    b.price = (float)atof(f[10].c_str());
    copyText(b.bookingDate, f[11], sizeof(b.bookingDate));
    copyText(b.showDate, f[12], sizeof(b.showDate));
    copyText(b.showTime, f[13], sizeof(b.showTime));
    copyText(b.movieName, f[14], sizeof(b.movieName));
    if (f[15] == "Canceled") b.isCanceled = 1;
    else b.isCanceled = 0;
    return true;
}

// Creates Tickets.txt (with its heading lines) if it does not exist
int ensureBookingFileHeader(void) {
    ifstream check(TICKET_FILE);
    if (check) return 0;
    check.close();
    
    ofstream out(TICKET_FILE);
    if (out) writeTicketHeader(out);
    return 0;
}

void loadBookings(Booking bookings[], int *count) {
    if (bookings == NULL || count == NULL) return;
    
    *count = 0;
    ifstream fp(TICKET_FILE);
    if (!fp) return;
    
    string line;
    Booking b;
    while (*count < MAX_BOOKINGS && getline(fp, line)) {
        if (parseTicketLine(line, b) && b.isCanceled == 0) {
            bookings[*count] = b;
            (*count)++;
        }
    }
}

void loadAllBookings(Booking bookings[], int *count) {
    if (bookings == NULL || count == NULL) return;
    
    *count = 0;
    ifstream fp(TICKET_FILE);
    if (!fp) return;
    
    string line;
    Booking b;
    while (*count < MAX_BOOKINGS && getline(fp, line)) {
        if (parseTicketLine(line, b)) {
            bookings[*count] = b;
            (*count)++;
        }
    }
}

/* ---------- BOOKING HISTORY FILE (readable in Notepad) ---------- */

// Writes the active bookings into Booking_History.txt
void exportHistory(void) {
    static Booking bookings[MAX_BOOKINGS];
    int count = 0;
    
    loadBookings(bookings, &count);   // canceled bookings are not included
    
    ofstream fp(HISTORY_FILE);
    if (!fp) return;
    
    fp << "========== BOOKING HISTORY ==========\n";
    fp << "Total records: " << count << "\n\n";
    
    for (int i = 0; i < count; i++) {
        fp << "Booking ID  : " << bookings[i].bookingID << "\n"
           << "Transaction : " << bookings[i].transactionID << "\n"
           << "Customer    : " << bookings[i].customerName << "\n"
           << "Contact     : " << bookings[i].contact << "\n"
           << "Movie       : " << bookings[i].movieName << " (ID " << bookings[i].movieCode << ")\n"
           << "Show ID     : " << bookings[i].showID << "\n"
           << "Show        : " << bookings[i].showDate << "  " << bookings[i].showTime << "\n"
           << "Seat        : Row " << bookings[i].seatRow << ", Column " << bookings[i].seatCol << "\n"
           << "Price       : Rs " << fixed << setprecision(2) << bookings[i].price << "\n"
           << "Booked On   : " << bookings[i].bookingDate << "\n"
           << "----------------------------------------\n";
    }
}

void saveBooking(Booking *b) {
    if (b == NULL) return;
    
    ensureBookingFileHeader();
    
    ofstream fp(TICKET_FILE, ios::app);
    if (!fp) {
        cout << "Error: Cannot open ticket file!\n";
        return;
    }
    
    writeTicketLine(fp, *b);
    fp.close();
    exportHistory();
}

void updateBookingFile(Booking bookings[], int count) {
    if (bookings == NULL) return;
    
    ofstream fp(TICKET_FILE);
    if (!fp) {
        cout << "Error: Cannot update booking file!\n";
        return;
    }
    
    writeTicketHeader(fp);
    for (int i = 0; i < count; i++) {
        writeTicketLine(fp, bookings[i]);
    }
    fp.close();
    exportHistory();
}

/* ---------- MOVIE MANAGEMENT FUNCTIONS ---------- */

void initializeMovie(Movie *m) {
    if (m == NULL) return;
    
    int i, j;
    for (i = 0; i < MAX_SEATS; i++) {
        for (j = 0; j < MAX_SEATS; j++) {
            m->seat[i][j] = 0;
        }
    }
    
    for (i = 0; i < MAX_CUSTOMERS; i++) {
        strcpy(m->customername[i], "");
    }
    
    m->basic = 0;
    m->mid = 0;
    m->special = 0;
    m->moviestatus = 1;
    m->totalSeats = MAX_SEATS * MAX_SEATS;
    m->bookedSeats = 0;
    m->priceBasic = 150.0;
    m->priceMid = 250.0;
    m->priceSpecial = 350.0;
    m->duration = 120;
    strcpy(m->genre, "General");
}

/* Lists every movie that has shows (ID, name, number of shows) so the admin can pick an ID */
int displayMoviesWithShows(void) {
    static Movie movies[MAX_MOVIES];
    int count = 0, i, j, shown = 0, showCount;
    
    ensureMovieFileHeader();
    loadMovies(movies, &count);
    
    cout << "\n+------------+----------------------+-----------------+--------+\n";
    cout << "| Movie ID   | Movie Name           | Genre           | Shows  |\n";
    cout << "+------------+----------------------+-----------------+--------+\n";
    
    for (i = 0; i < count; i++) {
        int seen = 0;
        for (j = 0; j < i; j++) {
            if (movies[j].moviecode == movies[i].moviecode) { seen = 1; break; }
        }
        if (seen) continue;
        
        showCount = 0;
        for (j = 0; j < count; j++) {
            if (movies[j].moviecode == movies[i].moviecode) showCount++;
        }
        cout << "| " << left << setw(10) << movies[i].moviecode << " | " << left << setw(20)
             << string(movies[i].moviename).substr(0, 20) << " | " << left << setw(15)
             << string(movies[i].genre).substr(0, 15) << " | " << left << setw(6) << showCount
             << " |\n";
        shown++;
    }
    
    if (shown == 0) {
        cout << "| No movies available.                                         |\n";
    }
    cout << "+------------+----------------------+-----------------+--------+\n\n";
    return shown;
}

/* ---------- MOVIE INFO (movie details, separate from shows) ---------- */

int ensureMovieInfoFile(void) {
    ifstream check(MOVIE_INFO_FILE);
    if (check) return 1;
    check.close();
    
    ofstream out(MOVIE_INFO_FILE);
    if (!out) return 0;
    out << "# MOVIES - one movie per line, fields separated by |\n";
    out << "# MovieID|Movie|Genre|Minutes|PriceBasic|PriceMid|PriceSpecial\n";
    return 1;
}

void loadMovieInfo(MovieInfo list[], int *count) {
    *count = 0;
    if (!ensureMovieInfoFile()) return;
    
    ifstream fp(MOVIE_INFO_FILE);
    if (!fp) return;
    
    string line;
    string f[20];
    while (*count < MAX_MOVIE_INFO && getline(fp, line)) {
        line.erase(line.find_last_not_of("\r\n") + 1);
        if (line.empty() || line[0] == '#') continue;
        if (!splitFields(line, 7, f)) continue;
        
        MovieInfo *mi = &list[*count];
        memset(mi, 0, sizeof(MovieInfo));
        mi->moviecode = atoi(f[0].c_str());
        copyText(mi->moviename, f[1], MAX_NAME_LEN);
        copyText(mi->genre, f[2], 30);
        mi->duration = atoi(f[3].c_str());
        mi->priceBasic = (float)atof(f[4].c_str());
        mi->priceMid = (float)atof(f[5].c_str());
        mi->priceSpecial = (float)atof(f[6].c_str());
        (*count)++;
    }
}

void saveMovieInfo(MovieInfo list[], int count) {
    ofstream fp(MOVIE_INFO_FILE);
    if (!fp) {
        cout << "Error: Cannot save movie info!\n";
        return;
    }
    fp << "# MOVIES - one movie per line, fields separated by |\n";
    fp << "# MovieID|Movie|Genre|Minutes|PriceBasic|PriceMid|PriceSpecial\n";
    fp << fixed << setprecision(2);
    
    for (int i = 0; i < count; i++) {
        fp << list[i].moviecode << '|' << cleanText(list[i].moviename) << '|'
           << cleanText(list[i].genre) << '|' << list[i].duration << '|'
           << list[i].priceBasic << '|' << list[i].priceMid << '|'
           << list[i].priceSpecial << '\n';
    }
}

int findMovieInfo(MovieInfo list[], int count, int movieCode) {
    int i;
    for (i = 0; i < count; i++) {
        if (list[i].moviecode == movieCode) return i;
    }
    return -1;
}

// Adds movies that exist in the show file but not in MovieInfo (old data)
void syncMovieInfo(void) {
    static Movie movies[MAX_MOVIES];
    static MovieInfo list[MAX_MOVIE_INFO];
    int movieCount = 0, infoCount = 0, i, changed = 0;
    
    ensureMovieFileHeader();
    loadMovies(movies, &movieCount);
    loadMovieInfo(list, &infoCount);
    
    for (i = 0; i < movieCount; i++) {
        if (findMovieInfo(list, infoCount, movies[i].moviecode) < 0 && infoCount < MAX_MOVIE_INFO) {
            MovieInfo *mi = &list[infoCount++];
            mi->moviecode = movies[i].moviecode;
            strcpy(mi->moviename, movies[i].moviename);
            strcpy(mi->genre, movies[i].genre);
            mi->duration = movies[i].duration;
            mi->priceBasic = movies[i].priceBasic;
            mi->priceMid = movies[i].priceMid;
            mi->priceSpecial = movies[i].priceSpecial;
            changed = 1;
        }
    }
    if (changed) saveMovieInfo(list, infoCount);
}

// Sequential ID (101, 102, ...). MovieInfo is never purged, so IDs stay consistent after restart
int getNextMovieCode(void) {
    static Movie movies[MAX_MOVIES];
    static MovieInfo list[MAX_MOVIE_INFO];
    int movieCount = 0, infoCount = 0, i;
    int maxCode = FIRST_MOVIE_ID - 1;
    
    loadMovies(movies, &movieCount);
    loadMovieInfo(list, &infoCount);
    
    for (i = 0; i < infoCount; i++) {
        if (list[i].moviecode > maxCode) maxCode = list[i].moviecode;
    }
    for (i = 0; i < movieCount; i++) {
        if (movies[i].moviecode > maxCode) maxCode = movies[i].moviecode;
    }
    return maxCode + 1;
}

// Reads a 10-digit contact number (asks again until valid)
void readContact(char *contact) {
    while (1) {
        cout << "Enter Contact Number (10 digits): ";
        cin >> setw(20) >> contact;
        flushLine();
        
        if (strlen(contact) == 10 && strspn(contact, "0123456789") == 10) return;
        cout << "Invalid contact number! Please enter exactly 10 digits.\n";
    }
}

void inputMovieCode(Movie *m) {
    if (m == NULL) return;
    syncMovieInfo();
    m->moviecode = getNextMovieCode();
    cout << "Movie ID (auto): " << m->moviecode << "\n";
}

// Saves a new movie into MovieInfo
void registerMovie(Movie *m) {
    static MovieInfo list[MAX_MOVIE_INFO];
    int count = 0;
    
    loadMovieInfo(list, &count);
    if (count >= MAX_MOVIE_INFO) {
        cout << "[ERROR] Movie limit reached!\n";
        return;
    }
    
    MovieInfo *mi = &list[count++];
    mi->moviecode = m->moviecode;
    strcpy(mi->moviename, m->moviename);
    strcpy(mi->genre, m->genre);
    mi->duration = m->duration;
    mi->priceBasic = m->priceBasic;
    mi->priceMid = m->priceMid;
    mi->priceSpecial = m->priceSpecial;
    saveMovieInfo(list, count);
}

// Name/genre/duration changes are applied to MovieInfo and to every show of that movie
void applyMovieDetailChanges(Movie movies[], int count, Movie *edited) {
    static MovieInfo list[MAX_MOVIE_INFO];
    int infoCount = 0, i;
    
    for (i = 0; i < count; i++) {
        if (movies[i].moviecode == edited->moviecode) {
            strcpy(movies[i].moviename, edited->moviename);
            strcpy(movies[i].genre, edited->genre);
            movies[i].duration = edited->duration;
        }
    }
    
    loadMovieInfo(list, &infoCount);
    i = findMovieInfo(list, infoCount, edited->moviecode);
    if (i >= 0) {
        strcpy(list[i].moviename, edited->moviename);
        strcpy(list[i].genre, edited->genre);
        list[i].duration = edited->duration;
        saveMovieInfo(list, infoCount);
    }
}

// Index of another show in the hall at the same date and time, or -1
int findShowClash(int year, int month, int day, int show, Movie movies[], int count, int skipIndex) {
    int i;
    for (i = 0; i < count; i++) {
        if (i != skipIndex && movies[i].moviestatus == 1 && movies[i].year == year &&
            movies[i].month == month && movies[i].day == day && movies[i].show == show) {
            return i;
        }
    }
    return -1;
}


void inputMovieData(Movie *m) {
    if (m == NULL) return;
    
    initializeMovie(m);   // set defaults first, then the admin's values (nothing gets reset)
    
    cout << "Enter Movie Name: ";
    readText(m->moviename, sizeof(m->moviename));
    
    cout << "Enter Movie Genre (Action, Comedy, Drama, etc.): ";
    readText(m->genre, sizeof(m->genre));
    flushLine();
    
    cout << "Enter Movie Duration (minutes): ";
    m->duration = getValidInt(30, 300);
    
    cout << "\nEnter Basic Seat Price (Rs): ";
    m->priceBasic = getValidFloat(0, 9999);
    
    cout << "Enter Mid Seat Price (Rs): ";
    m->priceMid = getValidFloat(0, 9999);
    
    cout << "Enter Special Seat Price (Rs): ";
    m->priceSpecial = getValidFloat(0, 9999);
}

// Reads input like "1,3,5". 0 = all
void inputChoices(const char *prompt, int max, int selected[]) {
    char line[50];
    int i, ok, any;
    
    while (1) {
        cout << prompt;
        readText(line, 50);
        flushLine();
        
        ok = 1;
        any = 0;
        for (i = 0; i < max; i++) selected[i] = (strcmp(line, "0") == 0);
        if (strcmp(line, "0") == 0) return;
        
        for (i = 0; line[i] != '\0'; i++) {
            if (line[i] >= '1' && line[i] <= '0' + max) {
                selected[line[i] - '1'] = 1;
                any = 1;
            } else if (line[i] != ',' && line[i] != ' ') {
                ok = 0;
            }
        }
        if (ok && any) return;
        cout << "Invalid input! Please try again.\n";
    }
}

// Asks only for start date, number of days, weekdays and show times, then adds the shows
/* ---------- SCHEDULE: when a movie is shown ---------- */

string intToText(int number) {
    ostringstream out;
    out << number;
    return out.str();
}

// 2026-12-21
string dateToText(int year, int month, int day) {
    ostringstream out;
    out << setfill('0') << setw(4) << year << "-" << setw(2) << month << "-" << setw(2) << day;
    return out.str();
}

// 0 = Sunday ... 6 = Saturday
const char* getWeekdayName(int weekday) {
    const char *names[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    return names[weekday];
}

int getWeekday(int year, int month, int day) {
    tm date = {};
    date.tm_year = year - 1900;
    date.tm_mon = month - 1;
    date.tm_mday = day;
    date.tm_hour = 12;
    mktime(&date);
    return date.tm_wday;
}

// Gives the date that is "i" days after the start date (and its weekday)
void getScheduleDate(Schedule *s, int i, int *year, int *month, int *day, int *weekday) {
    tm date = {};
    date.tm_year = s->year - 1900;
    date.tm_mon = s->month - 1;
    date.tm_mday = s->day + i;
    date.tm_hour = 12;
    mktime(&date);
    *year = date.tm_year + 1900;
    *month = date.tm_mon + 1;
    *day = date.tm_mday;
    *weekday = date.tm_wday;
}

// How many dates will get shows
int countShowDates(Schedule *s) {
    int count = 0;
    for (int i = 0; i < s->totalDays; i++) {
        int year, month, day, weekday;
        getScheduleDate(s, i, &year, &month, &day, &weekday);
        if (s->days[weekday]) count++;
    }
    return count;
}

// How many show times are selected
int countShowTimes(Schedule *s) {
    int count = 0;
    for (int i = 0; i < MAX_SHOWS; i++) {
        if (s->shows[i]) count++;
    }
    return count;
}

void inputStartDate(Schedule *s) {
    cout << "\nStart Date:\n";
    displayAvailableDates();
    while (true) {
        getDateFromUser(&s->year, &s->month, &s->day);
        if (!isDateInPast(s->year, s->month, s->day)) break;
        cout << "That date has already passed! Please enter again.\n";
    }
    cout << "\nStart date: " << dateToText(s->year, s->month, s->day)
         << " (" << getWeekdayName(getWeekday(s->year, s->month, s->day)) << ")\n";
}

void inputRunDays(Schedule *s) {
    cout << "\nFor how many days will the movie run? (1-60): ";
    s->totalDays = getValidInt(1, 60);
}

// Asked every time (even for 1 day), so the admin always sees which day it is
void inputWeekdays(Schedule *s) {
    cout << "\nOn which day(s) will it be shown?\n";
    cout << "Start date " << dateToText(s->year, s->month, s->day) << " is a "
         << getWeekdayName(getWeekday(s->year, s->month, s->day)) << ".\n";
    cout << "1=Sun 2=Mon 3=Tue 4=Wed 5=Thu 6=Fri 7=Sat\n";
    inputChoices("Example 1,3,6 (0 for every day): ", 7, s->days);
}

void inputShowTimes(Schedule *s) {
    cout << "\n";
    displayShowTimings();
    inputChoices("Which show times? Example 1,3,4 (0 for all): ", MAX_SHOWS, s->shows);
}

// Shows everything that was entered so the admin can check it (and change it)
void displayReview(Movie *base, Schedule *s, bool isNewMovie) {
    int first = isNewMovie ? 7 : 1;      // item number of "Start Date"
    string text;
    int i;
    
    cout << "\n";
    cout << "+------------------------------------------------------------------------+\n";
    cout << "| REVIEW BEFORE SAVING                                                   |\n";
    cout << "+------------------------------------------------------------------------+\n";
    
    cout << "|     " << left << setw(14) << "Movie ID" << ": " << setw(50)
         << (intToText(base->moviecode) + (isNewMovie ? " (auto)" : "")) << " |\n";
    
    if (isNewMovie) {
        cout << "|  1. " << left << setw(14) << "Movie Name" << ": " << setw(50) << string(base->moviename).substr(0, 50) << " |\n";
        cout << "|  2. " << left << setw(14) << "Genre" << ": " << setw(50) << string(base->genre).substr(0, 50) << " |\n";
        cout << "|  3. " << left << setw(14) << "Duration" << ": " << setw(50) << (intToText(base->duration) + " min") << " |\n";
        cout << "|  4. " << left << setw(14) << "Basic Price" << ": Rs " << fixed << setprecision(2) << setw(47) << base->priceBasic << " |\n";
        cout << "|  5. " << left << setw(14) << "Mid Price" << ": Rs " << setw(47) << base->priceMid << " |\n";
        cout << "|  6. " << left << setw(14) << "Special Price" << ": Rs " << setw(47) << base->priceSpecial << " |\n";
    } else {
        cout << "|     " << left << setw(14) << "Movie Name" << ": " << setw(50) << string(base->moviename).substr(0, 50) << " |\n";
        cout << "|     " << left << setw(14) << "Genre" << ": " << setw(50) << string(base->genre).substr(0, 50) << " |\n";
    }
    
    text = dateToText(s->year, s->month, s->day);
    text += " (";
    text += getWeekdayName(getWeekday(s->year, s->month, s->day));
    text += ")";
    cout << "| " << right << setw(2) << first << ". " << left << setw(14) << "Start Date" << ": " << setw(50) << text << " |\n";
    
    text = intToText(s->totalDays) + " day(s)";
    cout << "| " << right << setw(2) << first + 1 << ". " << left << setw(14) << "Run For" << ": " << setw(50) << text << " |\n";
    
    text = "";
    int selectedDays = 0;
    for (i = 0; i < 7; i++) {
        if (s->days[i]) {
            if (selectedDays > 0) text += ", ";
            text += string(getWeekdayName(i)).substr(0, 3);
            selectedDays++;
        }
    }
    if (selectedDays == 7) text = "Every day";
    cout << "| " << right << setw(2) << first + 2 << ". " << left << setw(14) << "Weekdays" << ": " << setw(50) << text << " |\n";
    
    text = "";
    for (i = 0; i < MAX_SHOWS; i++) {
        if (s->shows[i]) {
            char timeStr[20];
            getShowTime(i + 1, timeStr);
            if (text != "") text += ", ";
            text += timeStr;
        }
    }
    cout << "| " << right << setw(2) << first + 3 << ". " << left << setw(14) << "Show Times" << ": " << setw(50) << text << " |\n";
    
    cout << "+------------------------------------------------------------------------+\n";
    
    int dates = countShowDates(s);
    int times = countShowTimes(s);
    text = intToText(dates * times) + " show(s) on " + intToText(dates) + " date(s):";
    cout << "| " << left << setw(70) << text << " |\n";
    
    text = "";
    for (i = 0; i < MAX_SHOWS; i++) {
        if (s->shows[i]) {
            char timeStr[20];
            getShowTime(i + 1, timeStr);
            if (text != "") text += ", ";
            if (timeStr[0] == '0') text += string(timeStr).substr(1);
            else text += timeStr;
        }
    }
    
    int printed = 0;
    for (i = 0; i < s->totalDays; i++) {
        int year, month, day, weekday;
        getScheduleDate(s, i, &year, &month, &day, &weekday);
        if (!s->days[weekday]) continue;
        
        if (printed == 12) {
            cout << "|    " << left << setw(67) << ("... and " + intToText(dates - 12) + " more date(s)") << " |\n";
            break;
        }
        cout << "|    " << left << setw(10) << dateToText(year, month, day) << "  " << setw(9)
             << getWeekdayName(weekday) << "  " << setw(44) << text << " |\n";
        printed++;
    }
    cout << "+------------------------------------------------------------------------+\n";
}

// Day/time check: returns how many shows clash with shows that are already saved
int showConflicts(Schedule *s, Movie movies[], int count) {
    int conflicts = 0;
    
    cout << "\n";
    for (int i = 0; i < s->totalDays; i++) {
        int year, month, day, weekday;
        getScheduleDate(s, i, &year, &month, &day, &weekday);
        if (!s->days[weekday]) continue;
        
        for (int show = 1; show <= MAX_SHOWS; show++) {
            if (!s->shows[show - 1]) continue;
            int clash = findShowClash(year, month, day, show, movies, count, -1);
            if (clash >= 0) {
                cout << "[CONFLICT] " << dateToText(year, month, day) << " " << left << setw(15)
                     << getShowName(show) << " - Hall is already booked by \""
                     << movies[clash].moviename << "\"\n";
                conflicts++;
            }
        }
    }
    return conflicts;
}

// Asks for the schedule, lets the admin check and change everything, then saves the shows.
// Returns how many shows were saved.
int addShowsFlow(Movie *base, bool isNewMovie) {
    static Movie movies[MAX_MOVIES];
    Schedule s;
    int count = 0, added = 0, choice, item, i;
    
    inputStartDate(&s);
    inputRunDays(&s);
    inputWeekdays(&s);
    inputShowTimes(&s);
    
    while (true) {
        displayReview(base, &s, isNewMovie);
        cout << "\nTo change something, enter its number.\n";
        cout << "0  = Save the shows\n";
        cout << "99 = Cancel (nothing is saved)\n";
        cout << "Choice: ";
        choice = getValidInt(0, 99);
        
        if (choice == 99) {
            cout << "\nCanceled. Nothing was saved.\n";
            return 0;
        }
        
        if (choice == 0) {
            if (countShowDates(&s) == 0) {
                cout << "\n[ERROR] None of the days match the selected weekdays.\n";
                cout << "Please change the Start Date, Run For or Weekdays.\n";
                continue;
            }
            
            loadMovies(movies, &count);
            int conflicts = showConflicts(&s, movies, count);
            if (conflicts == 0) break;
            
            cout << "\n[ERROR] " << conflicts << " show(s) cannot be scheduled (hall already booked).\n";
            cout << "1. Skip the conflicting shows and save the rest\n";
            cout << "2. Go back and change the date or time\n";
            cout << "0. Cancel\n";
            cout << "Choice: ";
            int answer = getValidInt(0, 2);
            if (answer == 0) {
                cout << "\nCanceled. Nothing was saved.\n";
                return 0;
            }
            if (answer == 1) break;
            continue;
        }
        
        // Change one item (movie details can only be changed for a new movie)
        item = isNewMovie ? choice : choice + 6;
        if (item < 1 || item > 10) {
            cout << "\n[ERROR] Invalid item number!\n";
            continue;
        }
        
        cout << "\n";
        if (item == 1) {
            cout << "Enter Movie Name: ";
            readText(base->moviename, sizeof(base->moviename));
            flushLine();
        } else if (item == 2) {
            cout << "Enter Movie Genre (Action, Comedy, Drama, etc.): ";
            readText(base->genre, sizeof(base->genre));
            flushLine();
        } else if (item == 3) {
            cout << "Enter Movie Duration (minutes): ";
            base->duration = getValidInt(30, 300);
        } else if (item == 4) {
            cout << "Enter Basic Seat Price (Rs): ";
            base->priceBasic = getValidFloat(0, 9999);
        } else if (item == 5) {
            cout << "Enter Mid Seat Price (Rs): ";
            base->priceMid = getValidFloat(0, 9999);
        } else if (item == 6) {
            cout << "Enter Special Seat Price (Rs): ";
            base->priceSpecial = getValidFloat(0, 9999);
        } else if (item == 7) {
            inputStartDate(&s);
        } else if (item == 8) {
            inputRunDays(&s);
        } else if (item == 9) {
            inputWeekdays(&s);
        } else {
            inputShowTimes(&s);
        }
    }
    
    // ---- Save the shows ----
    ofstream fp(FILE_NAME, ios::app);
    if (!fp) {
        cout << "Error: Cannot open file!\n";
        return 0;
    }
    
    cout << "\n";
    for (i = 0; i < s.totalDays; i++) {
        int year, month, day, weekday;
        getScheduleDate(&s, i, &year, &month, &day, &weekday);
        if (!s.days[weekday]) continue;
        
        for (int show = 1; show <= MAX_SHOWS; show++) {
            if (!s.shows[show - 1]) continue;
            
            Movie m = *base;
            m.year = year;
            m.month = month;
            m.day = day;
            m.show = show;
            m.showID = generateShowID(m.moviecode, year, month, day, show);
            
            cout << dateToText(year, month, day) << "  " << left << setw(15) << getShowName(show) << " : ";
            
            if (findShowClash(year, month, day, show, movies, count, -1) >= 0) {
                cout << "SKIP (hall already booked)\n";
            } else if (isDateToday(year, month, day) && !isBookingAllowed(&m)) {
                cout << "SKIP (show time has passed)\n";
            } else if (count >= MAX_MOVIES) {
                cout << "SKIP (show limit reached)\n";
            } else if (writeMovieLine(fp, m)) {
                movies[count] = m;
                count++;
                added++;
                cout << "Added (Show ID: " << m.showID << ")\n";
            } else {
                cout << "Save failed\n";
            }
        }
    }
    fp.close();
    
    cout << "\n[OK] " << added << " show(s) added.\n";
    
    // A new movie is saved (and its ID used) only when at least one show was saved
    if (isNewMovie && added > 0) {
        registerMovie(base);
    }
    return added;
}

void addNewMovie(void) {
    static MovieInfo list[MAX_MOVIE_INFO];
    Movie base;
    int infoCount = 0, i, choice;
    bool isNewMovie;
    
    clearScreen();
    displayHeader("ADD MOVIE / SHOW");
    syncMovieInfo();
    
    cout << "1. Add a new movie\n";
    cout << "2. Add a new show to an existing movie\n";
    cout << "Choice: ";
    choice = getValidInt(1, 2);
    
    if (choice == 1) {
        isNewMovie = true;
        system("cls");
        inputMovieCode(&base);
        inputMovieData(&base);
    } else {
        isNewMovie = false;
        loadMovieInfo(list, &infoCount);
        if (infoCount == 0) {
            cout << "\n[ERROR] Please add a movie first!\n";
            pressAnyKey();
            return;
        }
        
        cout << "\nExisting movies:\n";
        for (i = 0; i < infoCount; i++) {
            cout << "  ID " << list[i].moviecode << " - " << list[i].moviename << " ("
                 << list[i].genre << ", " << list[i].duration << " min)\n";
        }
        
        cout << "\nEnter Movie ID: ";
        int index = findMovieInfo(list, infoCount, getValidInt(1, 1000000));
        if (index < 0) {
            cout << "\n[ERROR] Movie ID not found!\n";
            pressAnyKey();
            return;
        }
        
        initializeMovie(&base);
        base.moviecode = list[index].moviecode;
        strcpy(base.moviename, list[index].moviename);
        strcpy(base.genre, list[index].genre);
        base.duration = list[index].duration;
        base.priceBasic = list[index].priceBasic;
        base.priceMid = list[index].priceMid;
        base.priceSpecial = list[index].priceSpecial;
        cout << "\nSelected: " << base.moviename << " (ID " << base.moviecode << ")\n";
    }
    
    int added = addShowsFlow(&base, isNewMovie);
    
    if (isNewMovie && added == 0) {
        cout << "\n[NOTE] No show was saved, so this movie was not added (its ID is still free).\n";
        pressAnyKey();
        return;
    }
    
    cout << "\nAdd another date/time for this movie? (1-Yes/0-No): ";
    while (getValidInt(0, 1) == 1) {
        addShowsFlow(&base, false);
        cout << "\nAdd another date/time for this movie? (1-Yes/0-No): ";
    }
    
    pressAnyKey();
}


int isMovieCodeDuplicate(int movieCode) {
    static Movie temp[MAX_MOVIES];
    int count = 0, i;
    
    loadMovies(temp, &count);
    for (i = 0; i < count; i++) {
        if (temp[i].moviecode == movieCode) return 1;
    }
    return 0;
}

int getMovieIndex(int movieCode, Movie movies[], int count) {
    if (movies == NULL) return -1;
    
    int i;
    for (i = 0; i < count; i++) {
        if (movies[i].moviecode == movieCode && movies[i].moviestatus == 1) {
            return i;
        }
    }
    return -1;
}


void displayMovieDetails(Movie *m) {
    if (m == NULL) return;
    
    char timeStr[20];
    getShowTime(m->show, timeStr);
    char dateStr[20];
    { ostringstream ss; ss << setfill('0') << right << setw(4) << m->year << setfill(' ') << "-"
         << setfill('0') << right << setw(2) << m->month << setfill(' ') << "-"
         << setfill('0') << right << setw(2) << m->day << setfill(' '); strcpy(dateStr, ss.str().c_str()); }
    
    int isPast = isDateInPast(m->year, m->month, m->day);
    int canBook = isBookingAllowed(m);
    char bookingStatus[50];
    getBookingBlockReason(m, bookingStatus, sizeof(bookingStatus));
    
    cout << "\n";
    cout << "+----------------------------------------------------+\n";
    cout << "| MOVIE DETAILS                                      |\n";
    cout << "+----------------------------------------------------+\n";
    cout << "| ID          : " << left << setw(36) << m->moviecode << " |\n";
    cout << "| Name        : " << left << setw(36) << string(m->moviename).substr(0, 36) << " |\n";
    cout << "| Genre       : " << left << setw(36) << string(m->genre).substr(0, 36) << " |\n";
    { ostringstream ss; ss << "Duration    : " << m->duration << " min"; cout << "| " << left << setw(50) << ss.str() << " |\n"; }
    cout << "| Date        : " << left << setw(36) << string(dateStr).substr(0, 36) << " |\n";
    cout << "| Show        : " << left << setw(36) << string(getShowName(m->show)).substr(0, 36) << " |\n";
    cout << "| Show Time   : " << left << setw(36) << string(timeStr).substr(0, 36) << " |\n";
    cout << "| Show ID     : " << left << setw(36) << m->showID << " |\n";
    cout << "| Status      : " << left << setw(36) << string((isPast ? "Completed" : (m->moviestatus ? "Active" : "Inactive"))).substr(0, 36) << " |\n";
    cout << "| Booking     : " << left << setw(36) << string((canBook ? "Available" : "Closed")).substr(0, 36) << " |\n";
    if (!canBook) {
        cout << "| Reason      : " << left << setw(36) << string(bookingStatus).substr(0, 36) << " |\n";
    }
    cout << "| Total Seats : " << left << setw(36) << m->totalSeats << " |\n";
    cout << "| Booked      : " << left << setw(36) << m->bookedSeats << " |\n";
    cout << "| Available   : " << left << setw(36) << (m->totalSeats - m->bookedSeats) << " |\n";
    cout << "| Prices:                                            |\n";
    cout << "|   Basic     : Rs " << fixed << setprecision(2) << left << setw(33) << m->priceBasic << " |\n";
    cout << "|   Mid       : Rs " << fixed << setprecision(2) << left << setw(33) << m->priceMid << " |\n";
    cout << "|   Special   : Rs " << fixed << setprecision(2) << left << setw(33) << m->priceSpecial << " |\n";
    cout << "+----------------------------------------------------+\n";
}

void displayAllMovies(void) {
    static Movie movies[MAX_MOVIES];
    int count = 0;
    int displayOption;
    
    clearScreen();
    displayHeader("ALL MOVIES");
    
    loadMovies(movies, &count);
    
    if (count == 0) {
        cout << "No movies found in the system.\n";
        pressAnyKey();
        return;
    }
    
    cout << "Total Active Shows: " << count << "\n\n";
    
    cout << "Select display option:\n";
    cout << "1. Show all shows individually\n";
    cout << "2. Group by movie\n";
    cout << "Enter choice: ";
    displayOption = getValidInt(1, 2);
    
    if (displayOption == 1) {
        int i;
        for (i = 0; i < count; i++) {
            cout << "Show #" << (i + 1) << ":\n";
            displayMovieDetails(&movies[i]);
            cout << "\n";
        }
    } else {
        int i;
        int processed[MAX_MOVIES] = {0};
        for (i = 0; i < count; i++) {
            if (processed[i]) continue;
            
            cout << "\nMovie: " << movies[i].moviename << " (ID: " << movies[i].moviecode << ")\n";
            cout << "+----+----------------+------------+------------+-----------+-------------------+\n";
            cout << "| #  | Show           | Time       | Date       | Available | Status            |\n";
            cout << "+----+----------------+------------+------------+-----------+-------------------+\n";
            
            int showCount = 0;
            int j;
            for (j = i; j < count; j++) {
                if (movies[j].moviecode == movies[i].moviecode && movies[j].moviestatus == 1) {
                    char timeStr[20];
                    char dateStr[20];
                    char status[50];
                    getShowTime(movies[j].show, timeStr);
                    { ostringstream ss; ss << setfill('0') << right << setw(4) << movies[j].year << setfill(' ') << "-"
                         << setfill('0') << right << setw(2) << movies[j].month << setfill(' ') << "-"
                         << setfill('0') << right << setw(2) << movies[j].day << setfill(' '); strcpy(dateStr, ss.str().c_str()); }
                    getShortStatus(&movies[j], status);
                    
                    cout << "| " << left << setw(2) << (showCount + 1) << " | " << left << setw(14)
                         << getShowName(movies[j].show) << " | " << left << setw(10) << timeStr << " | "
                         << left << setw(10) << dateStr << " | " << left << setw(9)
                         << (movies[j].totalSeats - movies[j].bookedSeats) << " | " << left << setw(17)
                         << status << " |\n";
                    processed[j] = 1;
                    showCount++;
                }
            }
            cout << "+----+----------------+------------+------------+-----------+-------------------+\n";
        }
    }
    
    pressAnyKey();
}

void displayMovieSchedule(void) {
    static Movie movies[MAX_MOVIES];
    int count = 0;
    int year, month, day;
    int showAll = 0;
    
    clearScreen();
    displayHeader("MOVIE SCHEDULE");
    
    cout << "1. View shows for a specific date\n";
    cout << "2. View all upcoming shows\n";
    cout << "Enter choice: ";
    int choice = getValidInt(1, 2);
    
    if (choice == 1) {
        cout << "\nEnter date to view schedule:\n";
        getDateFromUser(&year, &month, &day);
    } else {
        showAll = 1;
    }
    
    loadMovies(movies, &count);
    
    if (count == 0) {
        cout << "No movies found in the system.\n";
        pressAnyKey();
        return;
    }
    
    cout << "\n+----+---------------------+----------------+------------+------------+-----------+-------------------+\n";
    cout << "| #  | Movie Name          | Show           | Time       | Date       | Available | Status            |\n";
    cout << "+----+---------------------+----------------+------------+------------+-----------+-------------------+\n";
    
    int found = 0;
    int i;
    for (i = 0; i < count; i++) {
        int showDate = 0;
        if (showAll) {
            if (!isDateInPast(movies[i].year, movies[i].month, movies[i].day)) {
                showDate = 1;
            }
        } else {
            if (movies[i].year == year && movies[i].month == month && 
                movies[i].day == day && movies[i].moviestatus == 1) {
                showDate = 1;
            }
        }
        
        if (showDate) {
            char timeStr[20];
            char dateStr[20];
            char status[50];
            getShowTime(movies[i].show, timeStr);
            { ostringstream ss; ss << setfill('0') << right << setw(4) << movies[i].year << setfill(' ') << "-"
                 << setfill('0') << right << setw(2) << movies[i].month << setfill(' ') << "-"
                 << setfill('0') << right << setw(2) << movies[i].day << setfill(' '); strcpy(dateStr, ss.str().c_str()); }
            getShortStatus(&movies[i], status);
            
            cout << "| " << left << setw(2) << (found + 1) << " | " << left << setw(19)
                 << string(movies[i].moviename).substr(0, 19) << " | " << left << setw(14)
                 << getShowName(movies[i].show) << " | " << left << setw(10) << timeStr << " | "
                 << left << setw(10) << dateStr << " | " << left << setw(9)
                 << (movies[i].totalSeats - movies[i].bookedSeats) << " | " << left << setw(17)
                 << status << " |\n";
            found++;
        }
    }
    
    if (found == 0) {
        cout << "| No shows found for the selected criteria.                                                           |\n";
    }
    cout << "+----+---------------------+----------------+------------+------------+-----------+-------------------+\n";
    
    pressAnyKey();
}

void updateMovie(void) {
    static Movie movies[MAX_MOVIES];
    int count = 0;
    int updateCode;
    int showIndex;
    
    clearScreen();
    displayHeader("UPDATE MOVIE SHOW");
    
    if (displayMoviesWithShows() == 0) {
        pressAnyKey();
        return;
    }
    
    cout << "Enter Movie ID to update: ";
    while (!(cin >> updateCode) || updateCode < 0) {
        cout << "Invalid input! Enter a positive number: ";
        flushLine();
    }
    flushLine();
    
    loadMovies(movies, &count);
    
    int showCount = 0;
    int showIndices[MAX_MOVIES];
    int i;
    for (i = 0; i < count; i++) {
        if (movies[i].moviecode == updateCode && movies[i].moviestatus == 1) {
            showIndices[showCount++] = i;
        }
    }
    
    if (showCount == 0) {
        cout << "\n[ERROR] Movie ID " << updateCode << " not found!\n";
        pressAnyKey();
        return;
    }
    
    cout << "\nShows found for Movie ID " << updateCode << ":\n";
    displayMovieShows(movies, count, updateCode);
    
    cout << "\nSelect show number to update (1-" << showCount << "): ";
    int selection = getValidInt(1, showCount);
    showIndex = showIndices[selection - 1];
    
    cout << "\nCurrent Show Details:\n";
    displayMovieDetails(&movies[showIndex]);
    
    // Check if booking is closed for this show
    if (!isBookingAllowed(&movies[showIndex])) {
        cout << "\n[WARNING] This show is currently closed for bookings.\n";
        cout << "Updating may affect existing bookings.\n";
        cout << "Continue? (1-Yes/0-No): ";
        if (getValidInt(0, 1) == 0) {
            pressAnyKey();
            return;
        }
    }
    
    cout << "\nEnter new details (press Enter to keep current):\n";
    cout << "Enter Movie Name (current: " << movies[showIndex].moviename << "): ";
    string newName;
    getline(cin, newName);
    if (!newName.empty()) {
        copyText(movies[showIndex].moviename, newName, MAX_NAME_LEN);
    }
    
    cout << "Enter Genre (current: " << movies[showIndex].genre << "): ";
    string newGenre;
    getline(cin, newGenre);
    if (!newGenre.empty()) {
        copyText(movies[showIndex].genre, newGenre, 30);
    }
    
    cout << "Enter Duration in minutes (current: " << movies[showIndex].duration << "): ";
    string input;
    getline(cin, input);
    if (!input.empty()) {
        int newDuration = atoi(input.c_str());
        if (newDuration > 0) movies[showIndex].duration = newDuration;
    }
    
    int newYear = movies[showIndex].year, newMonth = movies[showIndex].month, newDay = movies[showIndex].day;
    
    cout << "\nSelect New Show Date (current: " << setfill('0') << right << setw(4)
         << newYear << setfill(' ') << "-" << setfill('0') << right << setw(2) << newMonth
         << setfill(' ') << "-" << setfill('0') << right << setw(2) << newDay
         << setfill(' ') << "):\n";
    displayAvailableDates();
    getDateFromUser(&newYear, &newMonth, &newDay);
    
    cout << "\nSelect Show Timing:\n";
    displayShowTimings();
    cout << "Enter show number (current: " << movies[showIndex].show << "): ";
    int newShow = getValidInt(1, MAX_SHOWS);
    
    int clash = findShowClash(newYear, newMonth, newDay, newShow, movies, count, showIndex);
    if (clash >= 0) {
        cout << "\n[ERROR] The hall is already booked by \"" << movies[clash].moviename
             << "\" at this date and time!\n";
        cout << "Please choose a different date or time. Nothing was saved.\n";
        pressAnyKey();
        return;
    }
    
    movies[showIndex].year = newYear;
    movies[showIndex].month = newMonth;
    movies[showIndex].day = newDay;
    movies[showIndex].show = newShow;
    movies[showIndex].showID = generateShowID(movies[showIndex].moviecode, newYear, newMonth, newDay, newShow);
    
    cout << "Enter Basic Price (current: Rs " << fixed << setprecision(2)
         << movies[showIndex].priceBasic << "): ";
    float newPrice = getValidFloat(0, 9999);
    movies[showIndex].priceBasic = newPrice;
    
    cout << "Enter Mid Price (current: Rs " << fixed << setprecision(2)
         << movies[showIndex].priceMid << "): ";
    newPrice = getValidFloat(0, 9999);
    movies[showIndex].priceMid = newPrice;
    
    cout << "Enter Special Price (current: Rs " << fixed << setprecision(2)
         << movies[showIndex].priceSpecial << "): ";
    newPrice = getValidFloat(0, 9999);
    movies[showIndex].priceSpecial = newPrice;
    
    applyMovieDetailChanges(movies, count, &movies[showIndex]);
    saveMovies(movies, count);
    cout << "\n[OK] Show updated successfully!\n";
    
    pressAnyKey();
}

// Parses "1,3,5-7" (or 0 for all) into selected[0..max-1]. Returns number selected (0 = invalid)
int parseSelection(const char *line, int max, int selected[]) {
    int i, n = 0, num = 0, start = -1, inNumber = 0;
    char buf[200];
    
    for (i = 0; i < max; i++) selected[i] = 0;
    
    if (strcmp(line, "0") == 0) {
        for (i = 0; i < max; i++) selected[i] = 1;
        return max;
    }
    
    strncpy(buf, line, sizeof(buf) - 2);
    buf[sizeof(buf) - 2] = '\0';
    strcat(buf, ",");
    
    for (i = 0; buf[i] != '\0'; i++) {
        char c = buf[i];
        if (c >= '0' && c <= '9') {
            num = num * 10 + (c - '0');
            inNumber = 1;
            if (num > 100000) return 0;
        } else if (c == ',' || c == ' ' || c == '-') {
            if (inNumber) {
                if (start >= 0) {                        // finishing a range like 5-7
                    int lo = start, hi = num, k;
                    if (lo > hi || lo < 1 || hi > max) return 0;
                    for (k = lo; k <= hi; k++) selected[k - 1] = 1;
                    start = -1;
                } else if (c == '-') {
                    start = num;
                } else {
                    if (num < 1 || num > max) return 0;
                    selected[num - 1] = 1;
                }
                num = 0;
                inNumber = 0;
            } else if (c == '-') {
                return 0;
            }
        } else {
            return 0;
        }
    }
    if (start >= 0) return 0;
    
    for (i = 0; i < max; i++) n += selected[i];
    return n;
}

void deleteMovie(void) {
    static Movie movies[MAX_MOVIES];
    static Booking bookings[MAX_BOOKINGS];
    int count = 0, bookingCount = 0;
    int deleteCode;
    int confirm;
    
    clearScreen();
    displayHeader("DELETE MOVIE SHOW");
    
    if (displayMoviesWithShows() == 0) {
        pressAnyKey();
        return;
    }
    
    cout << "Enter Movie ID to delete: ";
    while (!(cin >> deleteCode) || deleteCode < 0) {
        cout << "Invalid input! Enter a positive number: ";
        flushLine();
    }
    flushLine();
    
    loadMovies(movies, &count);
    
    int showCount = 0;
    int showIndices[MAX_MOVIES];
    int selected[MAX_MOVIES];
    int i, j;
    for (i = 0; i < count; i++) {
        if (movies[i].moviecode == deleteCode && movies[i].moviestatus == 1) {
            showIndices[showCount++] = i;
        }
    }
    
    if (showCount == 0) {
        cout << "\n[ERROR] Movie ID " << deleteCode << " not found!\n";
        pressAnyKey();
        return;
    }
    
    cout << "\nShows found for Movie ID " << deleteCode << ":\n";
    displayMovieShows(movies, count, deleteCode);
    
    int chosen;
    if (showCount > 1) {
        char line[200];
        while (1) {
            cout << "\nEnter show numbers to delete (example: 1,3 or 2-4, 0 = all shows): ";
            readText(line, 200);
            flushLine();
            chosen = parseSelection(line, showCount, selected);
            if (chosen > 0) break;
            cout << "Invalid input! Use numbers from 1 to " << showCount
                 << " (example: 1,3 or 2-4).\n";
        }
    } else {
        selected[0] = 1;
        chosen = 1;
    }
    
    // Show what will be deleted
    int bookedTickets = 0;
    cout << "\nShows selected for deletion (" << chosen << "):\n";
    for (i = 0; i < showCount; i++) {
        if (!selected[i]) continue;
        Movie *m = &movies[showIndices[i]];
        cout << "  " << (i + 1) << ". " << m->moviename << " | " << setfill('0') << right
             << setw(4) << m->year << setfill(' ') << "-" << setfill('0') << right << setw(2)
             << m->month << setfill(' ') << "-" << setfill('0') << right << setw(2) << m->day
             << setfill(' ') << " | " << getShowName(m->show) << " | Booked seats: "
             << m->bookedSeats << "\n";
        bookedTickets += m->bookedSeats;
    }
    
    cout << "\n[WARNING] This will delete the selected show(s)";
    if (bookedTickets > 0) {
        cout << " and cancel " << bookedTickets << " booked ticket(s)";
    }
    cout << "!\nAre you sure? (1-Yes/0-No): ";
    confirm = getValidInt(0, 1);
    
    if (confirm == 1) {
        loadAllBookings(bookings, &bookingCount);
        int canceledTickets = 0;
        
        for (i = 0; i < showCount; i++) {
            if (!selected[i]) continue;
            int showID = movies[showIndices[i]].showID;
            movies[showIndices[i]].moviestatus = 0;
            
            // Cancel bookings of the deleted show (same showID can be reused later)
            for (j = 0; j < bookingCount; j++) {
                if (bookings[j].showID == showID && bookings[j].isCanceled == 0) {
                    bookings[j].isCanceled = 1;
                    canceledTickets++;
                }
            }
        }
        
        saveMovies(movies, count);
        if (canceledTickets > 0) updateBookingFile(bookings, bookingCount);
        
        cout << "\n[OK] " << chosen << " show(s) deleted successfully!\n";
        if (canceledTickets > 0) {
            cout << "[OK] " << canceledTickets << " booked ticket(s) were canceled.\n";
        }
    } else {
        cout << "\nDeletion cancelled.\n";
    }
    
    pressAnyKey();
}

/* Deletes a whole movie: all its shows, its booked tickets and its movie ID entry */
void deleteWholeMovie(void) {
    static Movie movies[MAX_MOVIES];
    static MovieInfo list[MAX_MOVIE_INFO];
    static Booking bookings[MAX_BOOKINGS];
    int count = 0, infoCount = 0, bookingCount = 0;
    int i, j, deleteCode, confirm;
    
    clearScreen();
    displayHeader("DELETE MOVIE");
    
    syncMovieInfo();
    loadMovieInfo(list, &infoCount);
    loadMovies(movies, &count);
    
    if (infoCount == 0) {
        cout << "No movies available.\n";
        pressAnyKey();
        return;
    }
    
    cout << "+------------+----------------------+-----------------+--------+\n";
    cout << "| Movie ID   | Movie Name           | Genre           | Shows  |\n";
    cout << "+------------+----------------------+-----------------+--------+\n";
    for (i = 0; i < infoCount; i++) {
        int showCount = 0;
        for (j = 0; j < count; j++) {
            if (movies[j].moviecode == list[i].moviecode && movies[j].moviestatus == 1) showCount++;
        }
        cout << "| " << left << setw(10) << list[i].moviecode << " | " << left << setw(20)
             << string(list[i].moviename).substr(0, 20) << " | " << left << setw(15)
             << string(list[i].genre).substr(0, 15) << " | " << left << setw(6) << showCount
             << " |\n";
    }
    cout << "+------------+----------------------+-----------------+--------+\n\n";
    
    cout << "Enter Movie ID to delete (0 to go back): ";
    deleteCode = getValidInt(0, 1000000);
    if (deleteCode == 0) return;
    
    int infoIndex = findMovieInfo(list, infoCount, deleteCode);
    if (infoIndex < 0) {
        cout << "\n[ERROR] Movie ID " << deleteCode << " not found!\n";
        pressAnyKey();
        return;
    }
    
    int showTotal = 0;
    for (i = 0; i < count; i++) {
        if (movies[i].moviecode == deleteCode && movies[i].moviestatus == 1) showTotal++;
    }
    
    loadAllBookings(bookings, &bookingCount);
    int activeTickets = 0;
    for (i = 0; i < bookingCount; i++) {
        if (bookings[i].movieCode == deleteCode && bookings[i].isCanceled == 0) activeTickets++;
    }
    
    cout << "\nMovie : " << list[infoIndex].moviename << " (ID " << deleteCode << ")\n";
    cout << "Shows : " << showTotal << "\n";
    cout << "\n[WARNING] This will delete the whole movie and all of its show(s)";
    if (activeTickets > 0) {
        cout << " and cancel " << activeTickets << " booked ticket(s)";
    }
    cout << "!\nAre you sure? (1-Yes/0-No): ";
    confirm = getValidInt(0, 1);
    
    if (confirm == 1) {
        int canceledTickets = 0;
        string deletedName = list[infoIndex].moviename;
        
        for (i = 0; i < count; i++) {
            if (movies[i].moviecode == deleteCode) movies[i].moviestatus = 0;
        }
        for (i = 0; i < bookingCount; i++) {
            if (bookings[i].movieCode == deleteCode && bookings[i].isCanceled == 0) {
                bookings[i].isCanceled = 1;
                canceledTickets++;
            }
        }
        
        saveMovies(movies, count);
        if (canceledTickets > 0) updateBookingFile(bookings, bookingCount);
        
        // Remove the movie from MovieInfo
        int newCount = 0;
        for (i = 0; i < infoCount; i++) {
            if (list[i].moviecode != deleteCode) list[newCount++] = list[i];
        }
        saveMovieInfo(list, newCount);
        
        cout << "\n[OK] Movie \"" << deletedName << "\" deleted successfully!\n";
        if (canceledTickets > 0) {
            cout << "[OK] " << canceledTickets << " booked ticket(s) were canceled.\n";
        }
    } else {
        cout << "\nDeletion cancelled.\n";
    }
    
    pressAnyKey();
}

/* ---------- SEAT DISPLAY FUNCTIONS ---------- */

/* ---------- SEAT TYPE & PRICE (decided by the row) ---------- */

// row is 0-based. Rows 1-3 Basic, 4-7 Mid, 8-10 Special
int getSeatType(int row) {
    if (row < BASIC_LAST_ROW) return 1;
    if (row < MID_LAST_ROW) return 2;
    return 3;
}

const char* getSeatTypeName(int seatType) {
    switch (seatType) {
        case 1: return "Basic";
        case 2: return "Mid";
        default: return "Special";
    }
}

float getSeatPrice(Movie *m, int row) {
    switch (getSeatType(row)) {
        case 1: return m->priceBasic;
        case 2: return m->priceMid;
        default: return m->priceSpecial;
    }
}

// Cancel is allowed only if the show starts at least CANCEL_CUTOFF_MINUTES from now
int isCancelAllowed(int year, int month, int day, int show) {
    if (isDateInPast(year, month, day)) return 0;
    if (isDateToday(year, month, day)) {
        time_t t = time(NULL);
        struct tm *now = localtime(&t);
        int currentMinutes = now->tm_hour * 60 + now->tm_min;
        return currentMinutes <= getShowStartMinutes(show) - CANCEL_CUTOFF_MINUTES;
    }
    return 1;
}

// Last time to cancel, e.g. "05:00 PM" for a 06:00 PM show
void getCancelDeadline(int show, char *buffer) {
    int minutes = getShowStartMinutes(show) - CANCEL_CUTOFF_MINUTES;
    int hour = minutes / 60;
    int minute = minutes % 60;
    int hour12 = hour % 12;
    
    if (hour12 == 0) hour12 = 12;
    { ostringstream ss; ss << setfill('0') << right << setw(2) << hour12 << setfill(' ') << ":"
         << setfill('0') << right << setw(2) << minute << setfill(' ') << " "
         << (hour < 12 ? "AM" : "PM"); strcpy(buffer, ss.str().c_str()); }
}

void displaySeatLayout(Movie *m) {
    if (m == NULL) return;
    
    char timeStr[20];
    getShowTime(m->show, timeStr);
    
    cout << "\n      Movie: " << m->moviename << "\n";
    cout << "      Date: " << setfill('0') << right << setw(4) << m->year << setfill(' ')
         << "-" << setfill('0') << right << setw(2) << m->month << setfill(' ') << "-"
         << setfill('0') << right << setw(2) << m->day << setfill(' ') << "\n";
    cout << "      Show: " << getShowName(m->show) << " (" << timeStr << ")\n";
    cout << "      Show ID: " << m->showID << "\n";
    cout << "\n      SEAT LAYOUT\n";
    cout << "     +------------------------------+\n";
    cout << "     |";
    int i, j;
    for (j = 0; j < MAX_SEATS; j++) {
        cout << right << setw(2) << (j + 1) << " ";
    }
    cout << "|\n";
    cout << "     +------------------------------+\n";
    
    for (i = 0; i < MAX_SEATS; i++) {
        cout << " " << right << setw(2) << (i + 1) << "  |";
        for (j = 0; j < MAX_SEATS; j++) {
            cout << " " << (m->seat[i][j] == 0 ? 'O' : 'X') << " ";
        }
        cout << "|  " << left << setw(7) << (getSeatTypeName(getSeatType(i))) << " Rs "
             << fixed << setprecision(2) << getSeatPrice(m, i) << "\n";
    }
    cout << "     +------------------------------+\n";
    cout << "     O = Available  X = Booked\n";
    cout << "     Price depends on the row: Rows 1-" << BASIC_LAST_ROW << " Basic, Rows "
         << (BASIC_LAST_ROW + 1) << "-" << MID_LAST_ROW << " Mid, Rows "
         << (MID_LAST_ROW + 1) << "-" << MAX_SEATS << " Special\n\n";
    cout << "     Total Seats: " << m->totalSeats << "  |  Booked: " << m->bookedSeats
         << "  |  Available: " << (m->totalSeats - m->bookedSeats) << "\n";
}

/* ---------- BOOKING FUNCTIONS ---------- */

int getNextBookingID(void) {
    static Booking all[MAX_BOOKINGS];
    int count = 0, i, maxID = 0;
    
    loadAllBookings(all, &count);
    for (i = 0; i < count; i++) {
        if (all[i].bookingID > maxID) maxID = all[i].bookingID;
    }
    return maxID + 1;
}

void generateBookingID(Booking *b) {
    if (b == NULL) return;
    b->bookingID = getNextBookingID();
}

void bookTicket(void) {
    static Movie movies[MAX_MOVIES];
    int count = 0;
    int movieCode;
    int showIndex = -1;
    int row, col, seatType;
    char customerName[MAX_NAME_LEN];
    char contact[20];
    Booking newBooking;
    int numTickets;
    int showSelection;
    int transactionID = 0;
    int ticketsSaved = 0;
    char blockReason[100];
    
    clearScreen();
    displayHeader("BOOK TICKET");
    
    loadMovies(movies, &count);
    
    if (count == 0) {
        cout << "No movies available for booking.\n";
        pressAnyKey();
        return;
    }
    
    cout << "Available Movies:\n";
    cout << "+---------------------------------------+\n";
    cout << "| #  | Movie Name          | Movie ID   |\n";
    cout << "+----+---------------------+------------|\n";
    
    int uniqueMovies = 0;
    int movieCodes[MAX_MOVIES] = {0};
    int movieIndices[MAX_MOVIES] = {0};
    
    int i,j;
    for (i = 0; i < count; i++) {
        int alreadyAdded = 0;
        for (j = 0; j < uniqueMovies; j++) {
            if (movieCodes[j] == movies[i].moviecode) {
                alreadyAdded = 1;
                break;
            }
        }
        if (!alreadyAdded && movies[i].moviestatus == 1) {
            movieCodes[uniqueMovies] = movies[i].moviecode;
            movieIndices[uniqueMovies] = i;
            uniqueMovies++;
        }
    }
    
    for (i = 0; i < uniqueMovies; i++) {
        cout << "| " << left << setw(2) << (i + 1) << " | " << left << setw(19)
             << string((movies[movieIndices[i]].moviename)).substr(0, 19) << " | " << left
             << setw(10) << (movies[movieIndices[i]].moviecode) << " |\n";
    }
    cout << "+---------------------------------------+\n";
    
    cout << "\nEnter Movie ID: ";
    while (!(cin >> movieCode) || movieCode < 0) {
        cout << "Invalid input! Enter a positive number: ";
        flushLine();
    }
    flushLine();
    
    cout << "\nAvailable shows for this movie:\n";
    displayMovieShows(movies, count, movieCode);
    
    int showCount = 0;
    int showIndices[MAX_MOVIES];
    for (i = 0; i < count; i++) {
        if (movies[i].moviecode == movieCode && movies[i].moviestatus == 1) {
            if (!isDateInPast(movies[i].year, movies[i].month, movies[i].day) && 
                isBookingAllowed(&movies[i])) {
                showIndices[showCount++] = i;
            }
        }
    }
    
    if (showCount == 0) {
        cout << "\n[INFO] No upcoming shows available for booking for this movie!\n";
        cout << "       Shows may have already started or are fully booked.\n";
        pressAnyKey();
        return;
    }
    
    cout << "\nSelect show (1-" << showCount
         << ") - Only shows available for booking shown: ";
    showSelection = getValidInt(1, showCount);
    showIndex = showIndices[showSelection - 1];
    
    Movie *selectedMovie = &movies[showIndex];
    
    // Double-check booking allowed
    if (!isBookingAllowed(selectedMovie)) {
        getBookingBlockReason(selectedMovie, blockReason, sizeof(blockReason));
        cout << "\n[ERROR] Booking not allowed for this show.\n";
        cout << "Reason: " << blockReason << "\n";
        pressAnyKey();
        return;
    }
    
    displaySeatLayout(selectedMovie);
    
    if (selectedMovie->bookedSeats >= selectedMovie->totalSeats) {
        cout << "\n[INFO] Sorry, this show is fully booked!\n";
        pressAnyKey();
        return;
    }
    
    cout << "How many tickets do you want to book? ";
    numTickets = getValidInt(1, selectedMovie->totalSeats - selectedMovie->bookedSeats);
    
    cout << "\nEnter Customer Name: ";
    readText(customerName, sizeof(customerName));
    flushLine();
    readContact(contact);
    
    cout << "\nChoose your seats from the layout above. The price depends on the row.\n";
    
    float totalPrice = 0;
    int t;
    for (t = 0; t < numTickets; t++) {
        cout << "\n--- Ticket " << (t + 1) << " of " << numTickets << " ---\n";
        cout << "Select Seat (Row 1-10, Column 1-10):\n";
        cout << "Enter row: ";
        row = getValidInt(1, MAX_SEATS) - 1;
        cout << "Enter column: ";
        col = getValidInt(1, MAX_SEATS) - 1;
        
        if (selectedMovie->seat[row][col] == 1) {
            cout << "\n[ERROR] Seat already booked! Try again.\n";
            t--;
            continue;
        }
        
        seatType = getSeatType(row);
        cout << "Seat Row " << (row + 1) << ", Column " << (col + 1) << " is a "
             << getSeatTypeName(seatType) << " seat - Price: Rs " << fixed << setprecision(2)
             << getSeatPrice(selectedMovie, row) << "\n";
        
        selectedMovie->seat[row][col] = 1;
        strcpy(selectedMovie->customername[selectedMovie->bookedSeats], customerName);
        selectedMovie->bookedSeats++;
        
        float seatPrice = getSeatPrice(selectedMovie, row);
        totalPrice += seatPrice;
        
        memset(&newBooking, 0, sizeof(Booking));
        strcpy(newBooking.customerName, customerName);
        strcpy(newBooking.contact, contact);
        newBooking.movieCode = movieCode;
        newBooking.show = selectedMovie->show;
        newBooking.showID = selectedMovie->showID;
        newBooking.seatRow = row + 1;
        newBooking.seatCol = col + 1;
        newBooking.seatType = seatType;
        newBooking.price = seatPrice;
        strcpy(newBooking.movieName, selectedMovie->moviename);
        newBooking.isCanceled = 0;
        
        char timeStr[20];
        getShowTime(selectedMovie->show, timeStr);
        strcpy(newBooking.showTime, timeStr);
        
        char dateStr[20];
        { ostringstream ss; ss << setfill('0') << right << setw(4) << selectedMovie->year << setfill(' ') << "-"
             << setfill('0') << right << setw(2) << selectedMovie->month << setfill(' ')
             << "-" << setfill('0') << right << setw(2) << selectedMovie->day << setfill(' '); strcpy(dateStr, ss.str().c_str()); }
        strcpy(newBooking.showDate, dateStr);
        
        getCurrentDateTime(newBooking.bookingDate);
        
        generateBookingID(&newBooking);
        
        if (ticketsSaved == 0) {
            transactionID = newBooking.bookingID;
        }
        newBooking.transactionID = transactionID;
        
        saveBooking(&newBooking);
        ticketsSaved++;
        
        cout << "[OK] Ticket " << (t + 1) << " booked - Seat: Row " << (row + 1)
             << ", Column " << (col + 1) << ", " << getSeatTypeName(seatType) << ", Rs "
             << fixed << setprecision(2) << seatPrice << " (Booking ID: "
             << newBooking.bookingID << ", Transaction ID: " << transactionID << ")\n";
    }
    
    saveMovies(movies, count);
    
    char timeStr[20];
    getShowTime(selectedMovie->show, timeStr);
    char dateStr[20];
    { ostringstream ss; ss << setfill('0') << right << setw(4) << selectedMovie->year << setfill(' ') << "-"
         << setfill('0') << right << setw(2) << selectedMovie->month << setfill(' ')
         << "-" << setfill('0') << right << setw(2) << selectedMovie->day << setfill(' '); strcpy(dateStr, ss.str().c_str()); }
    
    cout << "\n========================================\n";
    cout << "[OK] Booking Summary\n";
    cout << "  Transaction ID: " << transactionID << "\n";
    cout << "  Customer: " << customerName << "\n";
    cout << "  Contact: " << contact << "\n";
    cout << "  Movie: " << selectedMovie->moviename << "\n";
    cout << "  Date: " << dateStr << "\n";
    cout << "  Show: " << getShowName(selectedMovie->show) << " (" << timeStr << ")\n";
    cout << "  Show ID: " << selectedMovie->showID << "\n";
    cout << "  Tickets Booked: " << ticketsSaved << "\n";
    cout << "  Total Price: Rs " << fixed << setprecision(2) << totalPrice << "\n";
    cout << "  Booking Date: " << newBooking.bookingDate << "\n";
    cout << "========================================\n";
    cout << "\n[INFO] Please arrive at least 15 minutes before show time.\n";
    
    pressAnyKey();
}

void cancelTicket(void) {
    static Movie movies[MAX_MOVIES];
    int count = 0;
    int bookingID;
    Booking bookings[MAX_BOOKINGS];
    int bookingCount = 0;
    int found = 0;
    int confirm;
    
    clearScreen();
    displayHeader("CANCEL TICKET");
    
    cout << "Enter Booking ID to cancel: ";
    while (!(cin >> bookingID) || bookingID < 0) {
        cout << "Invalid input! Enter a positive number: ";
        flushLine();
    }
    flushLine();
    
    loadMovies(movies, &count);
    loadAllBookings(bookings, &bookingCount);
    
    int i;
    for (i = 0; i < bookingCount; i++) {
        if (bookings[i].bookingID == bookingID && bookings[i].isCanceled == 0) {
            found = 1;
            cout << "\nBooking Found:\n";
            cout << "+----------------------------------------------------+\n";
            cout << "| Booking ID     : " << left << setw(33) << bookings[i].bookingID << " |\n";
            cout << "| Transaction ID : " << left << setw(33) << bookings[i].transactionID << " |\n";
            cout << "| Customer       : " << left << setw(33) << string(bookings[i].customerName).substr(0, 33) << " |\n";
            cout << "| Contact        : " << left << setw(33) << string(bookings[i].contact).substr(0, 33) << " |\n";
            cout << "| Movie          : " << left << setw(33) << string(bookings[i].movieName).substr(0, 33) << " |\n";
            cout << "| Movie ID       : " << left << setw(33) << bookings[i].movieCode << " |\n";
            cout << "| Show ID        : " << left << setw(33) << bookings[i].showID << " |\n";
            cout << "| Date           : " << left << setw(33) << string(bookings[i].showDate).substr(0, 33) << " |\n";
            cout << "| Show           : " << left << setw(33) << string(getShowName(bookings[i].show)).substr(0, 33) << " |\n";
            cout << "| Show Time      : " << left << setw(33) << string(bookings[i].showTime).substr(0, 33) << " |\n";
            { ostringstream ss; ss << "Seat           : Row " << bookings[i].seatRow << ", Col "
                 << bookings[i].seatCol; cout << "| " << left << setw(50) << ss.str() << " |\n"; }
            cout << "| Price          : Rs " << fixed << setprecision(2) << left << setw(30) << bookings[i].price << " |\n";
            cout << "| Booking Date   : " << left << setw(33) << string(bookings[i].bookingDate).substr(0, 33) << " |\n";
            cout << "+----------------------------------------------------+\n";
            
            int year, month, day;
            parseDate(bookings[i].showDate, year, month, day);
            
            char deadline[20];
            getCancelDeadline(bookings[i].show, deadline);
            
            if (!isCancelAllowed(year, month, day, bookings[i].show)) {
                cout << "\n[ERROR] This ticket cannot be canceled.\n";
                cout << "Tickets can only be canceled up to " << (CANCEL_CUTOFF_MINUTES / 60)
                     << " hour before the show starts.\n";
                cout << "The cancellation deadline for this show was " << deadline << " on "
                     << bookings[i].showDate << ".\n";
                break;
            }
            
            cout << "\n[INFO] You can cancel this ticket until " << deadline << " on "
                 << bookings[i].showDate << ".\n";
            
            cout << "\nCancel this booking? (1-Yes/0-No): ";
            confirm = getValidInt(0, 1);
            
            if (confirm == 1) {
                int movieIndex = -1, j;
                for (j = 0; j < count; j++) {
                    if (movies[j].showID == bookings[i].showID && movies[j].moviestatus == 1) {
                        movieIndex = j;
                        break;
                    }
                }
                
                if (movieIndex != -1) {
                    int *seat = &movies[movieIndex].seat[bookings[i].seatRow - 1][bookings[i].seatCol - 1];
                    if (*seat == 1 && movies[movieIndex].bookedSeats > 0) {
                        *seat = 0;
                        movies[movieIndex].bookedSeats--;
                    }
                    saveMovies(movies, count);
                }
                
                bookings[i].isCanceled = 1;
                updateBookingFile(bookings, bookingCount);
                
                cout << "\n[OK] Booking canceled successfully!\n";
            } else {
                cout << "\nCancellation cancelled.\n";
            }
            break;
        }
    }
    
    if (!found) {
        cout << "\n[ERROR] Booking ID " << bookingID << " not found or already canceled!\n";
    }
    
    pressAnyKey();
}

/* ==================== VIEW MY BOOKINGS ==================== */

void displayMyBookings(void) {
    Booking bookings[MAX_BOOKINGS];
    int count = 0;
    char customerName[MAX_NAME_LEN];
    char contact[20];
    int found = 0;
    float totalSpent = 0;
    int totalTickets = 0;
    
    clearScreen();
    displayHeader("MY BOOKINGS");
    
    cout << "Enter your name to view your bookings: ";
    readText(customerName, sizeof(customerName));
    flushLine();
    readContact(contact);
    
    loadBookings(bookings, &count);
    
    if (count == 0) {
        cout << "\nNo bookings found in the system.\n";
        pressAnyKey();
        return;
    }
    
    cout << "\n+------------+---------------------+------------+------------+---------+-----------+----------------------+-------------+\n";
    cout << "| Booking ID | Movie               | Date       | Show       | Seat    | Price     | Status               | Cancellable |\n";
    cout << "+------------+---------------------+------------+------------+---------+-----------+----------------------+-------------+\n";
    
    int i;
    for (i = 0; i < count; i++) {
        if (bookings[i].isCanceled == 0 && 
            strcmp(bookings[i].customerName, customerName) == 0 &&
            strcmp(bookings[i].contact, contact) == 0) {
            found = 1;
            char status[30];
            char cancellable[15];
            
            // Check if show has passed or started
            int year, month, day;
            parseDate(bookings[i].showDate, year, month, day);
            
            int canCancel = 1;
            if (isDateInPast(year, month, day)) {
                strcpy(status, "Completed");
                canCancel = 0;
            } else if (isDateToday(year, month, day)) {
                int showStart = getShowStartMinutes(bookings[i].show);
                time_t t = time(NULL);
                struct tm *now = localtime(&t);
                int currentMinutes = now->tm_hour * 60 + now->tm_min;
                if (currentMinutes >= showStart) {
                    strcpy(status, "Started");
                    canCancel = 0;
                } else {
                    strcpy(status, "Upcoming");
                }
            } else {
                strcpy(status, "Upcoming");
            }
            
            // Use the same rule as Cancel Ticket (up to 1 hour before the show)
            canCancel = isCancelAllowed(year, month, day, bookings[i].show);
            strcpy(cancellable, canCancel ? "Yes" : "No");
            
            char seatText[16];
            { ostringstream ss; ss << "R" << bookings[i].seatRow << " C" << bookings[i].seatCol; strcpy(seatText, ss.str().c_str()); }
            
            cout << "| " << left << setw(10) << bookings[i].bookingID << " | " << left << setw(19)
                 << string(bookings[i].movieName).substr(0, 19) << " | " << left << setw(10)
                 << bookings[i].showDate << " | " << left << setw(10) << bookings[i].showTime
                 << " | " << left << setw(7) << seatText << " | Rs" << fixed << setprecision(2)
                 << left << setw(7) << bookings[i].price << " | " << left << setw(20) << status
                 << " | " << left << setw(11) << cancellable << " |\n";
            
            totalSpent += bookings[i].price;
            totalTickets++;
        }
    }
    
    if (!found) {
        char noBookings[120];
        { ostringstream ss; ss << "No bookings found for customer: " << customerName; strcpy(noBookings, ss.str().c_str()); }
        cout << "| " << left << setw(117) << string(noBookings).substr(0, 117) << " |\n";
    }
    
    cout << "+------------+---------------------+------------+------------+---------+-----------+----------------------+-------------+\n";
    
    if (found) {
        cout << "\n";
        cout << "+----------------------------------------------------+\n";
        cout << "| SUMMARY FOR: " << left << setw(37) << string(customerName).substr(0, 37) << " |\n";
        cout << "+----------------------------------------------------+\n";
        cout << "| Total Tickets Booked : " << left << setw(27) << totalTickets << " |\n";
        cout << "| Total Amount Spent   : Rs " << fixed << setprecision(2) << left << setw(24) << totalSpent << " |\n";
        cout << "+----------------------------------------------------+\n";
        
        cout << "\n[INFO] To cancel a booking, go to 'Cancel Ticket' option and enter the Booking ID.\n";
        cout << "[NOTE] Tickets can only be canceled up to " << (CANCEL_CUTOFF_MINUTES / 60)
             << " hour before the show starts.\n";
    }
    
    pressAnyKey();
}

/* ---------- BOOKING HISTORY (ADMIN) ---------- */

void displayBookingHistory(void) {
    Booking bookings[MAX_BOOKINGS];
    int count = 0;
    float totalRevenue = 0;
    int totalTicketsSold = 0;
    int totalTransactions = 0;
    int processed[MAX_BOOKINGS] = {0};
    
    clearScreen();
    displayHeader("BOOKING HISTORY (ADMIN)");
    
    loadBookings(bookings, &count);
    
    if (count == 0) {
        cout << "No active bookings found.\n";
        pressAnyKey();
        return;
    }
    
    cout << "+--------+-------------+---------------------+------------+------------+------------------+---------+------------+\n";
    cout << "| Txn ID | Customer    | Movie               | Date       | Show       | Seats            | Tickets | Total      |\n";
    cout << "+--------+-------------+---------------------+------------+------------+------------------+---------+------------+\n";
    
    int i;
    for (i = 0; i < count; i++) {
        if (processed[i] || bookings[i].isCanceled == 1) {
            continue;
        }
        
        int transactionID = bookings[i].transactionID;
        char seatsList[512];
        seatsList[0] = '\0';
        float transactionTotal = 0;
        int ticketCount = 0;
        
        int j;
        for (j = i; j < count; j++) {
            if (!processed[j] && bookings[j].isCanceled == 0 && bookings[j].transactionID == transactionID) {
                char seatEntry[16];
                { ostringstream ss; ss << (ticketCount > 0 ? "," : "") << "R" << bookings[j].seatRow << "C"
                     << bookings[j].seatCol; strcpy(seatEntry, ss.str().c_str()); }
                
                if (strlen(seatsList) + strlen(seatEntry) < sizeof(seatsList) - 1) {
                    strcat(seatsList, seatEntry);
                }
                
                transactionTotal += bookings[j].price;
                ticketCount++;
                processed[j] = 1;
            }
        }
        
        cout << "| " << left << setw(6) << transactionID << " | " << left << setw(11)
             << string(bookings[i].customerName).substr(0, 11) << " | " << left << setw(19)
             << string(bookings[i].movieName).substr(0, 19) << " | " << left << setw(10)
             << bookings[i].showDate << " | " << left << setw(10) << bookings[i].showTime
             << " | " << left << setw(16) << string(seatsList).substr(0, 16) << " | " << left
             << setw(7) << ticketCount << " | Rs" << fixed << setprecision(2) << left
             << setw(8) << transactionTotal << " |\n";
        
        totalRevenue += transactionTotal;
        totalTicketsSold += ticketCount;
        totalTransactions++;
    }
    
    cout << "+--------+-------------+---------------------+------------+------------+------------------+---------+------------+\n";
    cout << "\n";
    cout << "+----------------------------------------------------+\n";
    cout << "| SUMMARY                                            |\n";
    cout << "+----------------------------------------------------+\n";
    cout << "| Total Transactions : " << left << setw(29) << totalTransactions << " |\n";
    cout << "| Total Tickets Sold : " << left << setw(29) << totalTicketsSold << " |\n";
    cout << "| Total Revenue      : Rs " << fixed << setprecision(2) << left << setw(26) << totalRevenue << " |\n";
    cout << "+----------------------------------------------------+\n";
    
    pressAnyKey();
}

/* ---------- MENU DISPLAY ---------- */

void displayMainMenu(void) {
    clearScreen();
    cout << "+----------------------------------------------------+\n";
    cout << "|            MOVIE TICKET BOOKING SYSTEM             |\n";
    cout << "+----------------------------------------------------+\n";
    cout << "|                                                    |\n";
    cout << "|  1. Admin Panel                                    |\n";
    cout << "|  2. User Panel                                     |\n";
    cout << "|  3. Today's Schedule                               |\n";
    cout << "|  4. View Show Timings                              |\n";
    cout << "|  5. View Movie Schedule                            |\n";
    cout << "|  6. Exit                                           |\n";
    cout << "|                                                    |\n";
    cout << "+----------------------------------------------------+\n";
    cout << "\nEnter your choice: ";
}

void displayAdminMenu(void) {
    clearScreen();
    cout << "+----------------------------------------------------+\n";
    cout << "|                    ADMIN PANEL                     |\n";
    cout << "+----------------------------------------------------+\n";
    cout << "|  1. Add New Movie Show                             |\n";
    cout << "|  2. Update Show                                    |\n";
    cout << "|  3. Delete Show                                    |\n";
    cout << "|  4. View Booking History                           |\n";
    cout << "|  5. View Movie Schedule                            |\n";
    cout << "|  6. Delete Movie                                   |\n";
    cout << "|  7. Back to Main Menu                              |\n";
    cout << "+----------------------------------------------------+\n";
    cout << "\nEnter your choice: ";
}

void displayUserMenu(void) {
    clearScreen();
    cout << "+----------------------------------------------------+\n";
    cout << "|                     USER PANEL                     |\n";
    cout << "+----------------------------------------------------+\n";
    cout << "|  1. Book Ticket                                    |\n";
    cout << "|  2. Cancel Ticket                                  |\n";
    cout << "|  3. View All Shows                                 |\n";
    cout << "|  4. View My Bookings                               |\n";
    cout << "|  5. Today's Schedule                               |\n";
    cout << "|  6. Back to Main Menu                              |\n";
    cout << "+----------------------------------------------------+\n";
    cout << "\nEnter your choice: ";
}

void displayMoviesByDate(void) {
    static Movie movies[MAX_MOVIES];
    int count = 0;
    char dateStr[20];
    
    clearScreen();
    displayHeader("MOVIES BY DATE");
    
    getCurrentDate(dateStr);
    cout << "Today's Date: " << dateStr << "\n\n";
    
    loadMovies(movies, &count);
    
    if (count == 0) {
        cout << "No movies found in the system.\n";
        pressAnyKey();
        return;
    }
    
    cout << "+----+---------------------+----------------+------------+-----------+-------------------+\n";
    cout << "| Shows for Today                                                                        |\n";
    cout << "+----+---------------------+----------------+------------+-----------+-------------------+\n";
    cout << "| #  | Movie Name          | Show           | Time       | Available | Status            |\n";
    cout << "+----+---------------------+----------------+------------+-----------+-------------------+\n";
    
    int i, found = 0;
    for (i = 0; i < count; i++) {
        char movieDate[20];
        { ostringstream ss; ss << setfill('0') << right << setw(4) << movies[i].year << setfill(' ') << "-"
             << setfill('0') << right << setw(2) << movies[i].month << setfill(' ') << "-"
             << setfill('0') << right << setw(2) << movies[i].day << setfill(' '); strcpy(movieDate, ss.str().c_str()); }
        
        if (strcmp(movieDate, dateStr) == 0 && movies[i].moviestatus == 1) {
            char timeStr[20];
            char status[50];
            getShowTime(movies[i].show, timeStr);
            getShortStatus(&movies[i], status);
            
            cout << "| " << left << setw(2) << (found + 1) << " | " << left << setw(19)
                 << string(movies[i].moviename).substr(0, 19) << " | " << left << setw(14)
                 << getShowName(movies[i].show) << " | " << left << setw(10) << timeStr << " | "
                 << left << setw(9) << (movies[i].totalSeats - movies[i].bookedSeats) << " | "
                 << left << setw(17) << status << " |\n";
            found++;
        }
    }
    
    if (found == 0) {
        cout << "| No shows scheduled for today.                                                          |\n";
    }
    cout << "+----+---------------------+----------------+------------+-----------+-------------------+\n";
    
    pressAnyKey();
}

/* ---------- MAIN FUNCTION ---------- */

int main(void) {
    int choice;
    
    clearScreen();
    cout << "\n";
    cout << "+----------------------------------------------------+\n";
    cout << "|                                                    |\n";
    cout << "|       WELCOME TO MOVIE TICKET BOOKING SYSTEM       |\n";
    cout << "|                                                    |\n";
    cout << "|               Initializing System...               |\n";
    cout << "|                                                    |\n";
    cout << "+----------------------------------------------------+\n";
    
    #ifdef _WIN32
       // Sleep(1000);
    #else
        sleep(1);
    #endif
    
    int movieFileReset = ensureMovieFileHeader();
    int bookingFileReset = ensureBookingFileHeader();
    exportHistory();   // keep Booking_History.txt in sync with Tickets.dat
    
    if (movieFileReset || bookingFileReset) {
        cout << "\n[INFO] Older data file(s) from a previous version were found.\n";
        if (movieFileReset) {
            cout << "       Movie.dat backed up as 'Movie_old_backup.dat'; a fresh one was started.\n";
        }
        if (bookingFileReset) {
            cout << "       Tickets.dat backed up as 'Tickets_old_backup.dat'; a fresh one was started.\n";
        }
        pressAnyKey();
    }
    
    do {
        displayMainMenu();
        if (!(cin >> choice)) {
            cout << "Invalid input! Please enter a number.\n";
            flushLine();
            continue;
        }
        flushLine();
        
        switch (choice) {
            
            case 1: { // Admin Panel
                if (!adminLogin()) {
                    break;
                }
                int adminChoice;
                do {
                    displayAdminMenu();
                    if (!(cin >> adminChoice)) {
                        cout << "Invalid input! Please enter a number.\n";
                        flushLine();
                        continue;
                    }
                    flushLine();
                    
                    switch (adminChoice) {
                        case 1: addNewMovie(); break;
                        case 2: updateMovie(); break;
                        case 3: deleteMovie(); break;
                        case 4: displayBookingHistory(); break;
                        case 5: displayMovieSchedule(); break;
                        case 6: deleteWholeMovie(); break;
                        case 7: break;
                        default: cout << "\nInvalid choice!\n"; pressAnyKey();
                    }
                } while (adminChoice != 7);
                break;
            }
            
            case 2: { // User Panel
                if (!userLogin()) {
                    break;
                }
                int userChoice;
                do {
                    displayUserMenu();
                    if (!(cin >> userChoice)) {
                        cout << "Invalid input! Please enter a number.\n";
                        flushLine();
                        continue;
                    }
                    flushLine();
                    
                    switch (userChoice) {
                        case 1: bookTicket(); break;
                        case 2: cancelTicket(); break;
                        case 3: displayAllMovies(); break;
                        case 4: displayMyBookings(); break;
                        case 5: displayMoviesByDate(); break;
                        case 6: break;
                        default: cout << "\nInvalid choice!\n"; pressAnyKey();
                    }
                } while (userChoice != 6);
                break;
            }
            
            case 3: // Today's Schedule
                displayMoviesByDate();
                break;
            
            case 4: // View Show Timings
                clearScreen();
                displayHeader("SHOW TIMINGS");
                displayShowTimings();
                cout << "\n";
                cout << "+----------------------------------------------------+\n";
                cout << "| IMPORTANT:                                         |\n";
                { ostringstream ss; ss << "Bookings close " << BOOKING_CUTOFF_MINUTES
                     << " minutes before show start time."; cout << "| " << left << setw(50) << ss.str() << " |\n"; }
                cout << "+----------------------------------------------------+\n";
                pressAnyKey();
                break;
            
            case 5: // View Movie Schedule
                displayMovieSchedule();
                break;
            
            case 6:
                clearScreen();
                cout << "\n+---------------------------------------------------+\n";
                cout << "|                                                   |\n";
                cout << "|     THANK YOU FOR USING OUR SYSTEM                |\n";
                cout << "|                                                   |\n";
                cout << "|     Have a Great Day!                             |\n";
                cout << "|                                                   |\n";
                cout << "+---------------------------------------------------+\n\n";
                break;
                
            default:
                cout << "\n[ERROR] Invalid choice! Please try again.\n";
                pressAnyKey();
        }
    } while (choice != 6);
    
    return 0;
}
