// ProjectTwo.cpp
// ABCU Advising Assistance Program
// Command-line C++ program with a simple menu to load course data, list courses, and show course info.
// Eriik Snyder
// 19 Oct 2025

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cctype>

using namespace std;

// --------------------------- Utilities ---------------------------

// Trim leading and trailing whitespace
static inline string trim(const string& s) 
{
    size_t start = 0;
    while (start < s.size() && isspace(static_cast<unsigned char>(s[start]))) start++;
    size_t end = s.size();
    while (end > start && isspace(static_cast<unsigned char>(s[end - 1]))) end--;
    return s.substr(start, end - start);
}

// Convert to uppercase for case-insensitive keys
static inline string toUpper(string s) 
{
    for (char& c : s) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    return s;
}

// Split a string by any of the delimiter characters
static vector<string> splitByAny(const string& s, const string& delims) 
{
    vector<string> out;
    string token;
    for (char ch : s) {
        if (delims.find(ch) != string::npos) 
        {
            if (!token.empty()) {
                out.push_back(token);
                token.clear();
            }
        } else {
            token.push_back(ch);
        }
    }
    if (!token.empty()) out.push_back(token);
    return out;
}

// Split a CSV line on commas without quote handling (assignment data is assumed simple)
static vector<string> splitCSV(const string& line) 
{
    vector<string> cols;
    string col;
    stringstream ss(line);
    while (getline(ss, col, ',')) 
    {
        cols.push_back(trim(col));
    }
    return cols;
}

// --------------------------- Data Model ---------------------------

struct Course 
{
    string id;                     // Example: "CS200"
    string title;                  // Example: "Data Structures"
    vector<string> prereqIds;      // Store prerequisite course IDs, uppercased
};

class CourseCatalog 
{
public:
    // Load courses from a CSV file into the catalog
    // Expected minimal format per line:
    // CourseID, CourseTitle, Prereq1|Prereq2   or   CourseID, CourseTitle, Prereq1 Prereq2
    bool loadFromFile(const string& filePath, string& err) 
    {
        clear();

        ifstream in(filePath);
        if (!in) {
            err = "Could not open file. Check the path and try again.";
            return false;
        }

        string line;
        size_t lineNum = 0;
        while (std::getline(in, line)) 
        {
            lineNum++;
            // Skip empty lines
            if (trim(line).empty()) continue;

            vector<string> cols = splitCSV(line);
            if (cols.size() < 2) 
            {
                err = "Format error on line " + to_string(lineNum) + ": expected at least CourseID and Title.";
                clear();
                return false;
            }

            Course c;
            c.id = toUpper(cols[0]);
            c.title = cols[1];

            // Combine any remaining columns as one prerequisites blob then split by common separators
            if (cols.size() >= 3) 
            {
                string rest;
                // Join remaining columns with a comma to allow both "CSV commas" and inside separators
                for (size_t i = 2; i < cols.size(); ++i) 
                {
                    if (!rest.empty()) rest.push_back(',');
                    rest += cols[i];
                }
                // Split rest by common delimiters
                vector<string> raw = splitByAny(rest, " ,;|");
                for (string& token : raw) 
                {
                    token = toUpper(trim(token));
                    if (!token.empty()) c.prereqIds.push_back(token);
                }
            }

            // Insert or overwrite
            courses[c.id] = c;
            ids.push_back(c.id);
        }

        loaded = true;
        sort(ids.begin(), ids.end()); // Keep an alphanumeric ordering snapshot
        return true;
    }

    // Print all course IDs and titles in alphanumeric order
    void printCourseList() const 
    {
        if (!loaded) 
        {
            cout << "Data not loaded. Choose option 1 first.\n";
            return;
        }
        cout << "\nComputer Science Course List (alphanumeric):\n";
        cout << "---------------------------------------------\n";
        for (const auto& id : ids) 
        {
            const auto& c = courses.at(id);
            cout << id << ": " << c.title << "\n";
        }
        cout << "---------------------------------------------\n\n";
    }

    // Print detailed info for a given course ID
    void printCourseInfo(const string& userInputId) const
    {
        if (!loaded) 
        {
            cout << "Data not loaded. Choose option 1 first.\n";
            return;
        }
        string key = toUpper(trim(userInputId));
        auto it = courses.find(key);
        if (it == courses.end()) 
        {
            cout << "Course '" << userInputId << "' not found.\n";
            return;
        }

        const Course& c = it->second;
        cout << "\n" << c.id << ": " << c.title << "\n";
        cout << "Prerequisites: ";
        if (c.prereqIds.empty()) 
        {
            cout << "None\n\n";
            return;
        }
        cout << "\n";
        for (const string& pid : c.prereqIds) 
        {
            auto pit = courses.find(pid);
            if (pit != courses.end()) 
            {
                cout << "  " << pid << " - " << pit->second.title << "\n";
            } 
            else 
            {
                cout << "  " << pid << " - " << "(title not found)\n";
            }
        }
        cout << "\n";
    }

    bool isLoaded() const { return loaded; }

    void clear() 
    {
        courses.clear();
        ids.clear();
        loaded = false;
    }

private:
    unordered_map<string, Course> courses;  // Fast lookup by course ID
    vector<string> ids;                     // Snapshot of IDs kept sorted for printing
    bool loaded = false;
};

// --------------------------- UI and Program Flow ---------------------------

static void printMenu() 
{
    cout << "================ ABCU Advising Assistance ================\n";
    cout << "1. Load data file into the data structure\n";
    cout << "2. Print an alphanumeric list of all courses\n";
    cout << "3. Print course information by course number\n";
    cout << "9. Exit\n";
    cout << "===========================================================\n";
    cout << "Enter choice: ";
}

int main() 
{
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    CourseCatalog catalog;
    string dataFileName;
    bool running = true;

    while (running) 
    {
        printMenu();

        string choiceLine;
        if (!getline(cin, choiceLine)) 
        {
            cout << "\nInput stream closed. Exiting.\n";
            break;
        }
        int choice = 0;
        try 
        {
            choice = stoi(trim(choiceLine));
        } catch (...) 
        {
            cout << "Please enter a valid numeric option.\n\n";
            continue;
        }

        switch (choice) 
        {
            case 1: 
            {
                cout << "Enter the course data file name (for example, courses.csv): ";
                if (!getline(cin, dataFileName)) 
                {
                    cout << "No input provided.\n\n";
                    break;
                }
                string err;
                if (catalog.loadFromFile(trim(dataFileName), err)) 
                {
                    cout << "Data loaded successfully from '" << trim(dataFileName) << "'.\n\n";
                } 
                else 
                {
                    cout << "Load failed: " << err << "\n\n";
                }
                break;
            }
            case 2: 
            {
                catalog.printCourseList();
                break;
            }
            case 3: 
            {
                if (!catalog.isLoaded()) 
                {
                    cout << "Data not loaded. Choose option 1 first.\n\n";
                    break;
                }
                cout << "Enter a course number to look up (for example, CS200): ";
                string id;
                if (!getline(cin, id)) 
                {
                    cout << "No input provided.\n\n";
                    break;
                }
                catalog.printCourseInfo(id);
                break;
            }
            case 9: 
            {
                cout << "Goodbye.\n";
                running = false;
                break;
            }
            default:
                cout << "Invalid option. Please choose 1, 2, 3, or 9.\n\n";
                break;
        }
    }

    return 0;
}
