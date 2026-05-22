#include <algorithm>
#include <chrono>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

struct SearchResult {
    string algorithm;
    string pattern;
    vector<int> matches;
    long long comparisons = 0;
    double executionTime = 0.0;
};

string textContent;
SearchResult lastStatistics;

void loadFile();
void manualInput();
void boyerMooreSearch();
void rabinKarpSearch();
void compareAlgorithms();
void printStatistics();

string trim(const string& value) {
    int start = 0;
    int end = static_cast<int>(value.size()) - 1;

    while (start <= end && isspace(static_cast<unsigned char>(value[start]))) {
        start++;
    }

    while (end >= start && isspace(static_cast<unsigned char>(value[end]))) {
        end--;
    }

    if (start > end) {
        return "";
    }

    return value.substr(start, end - start + 1);
}

vector<string> readPatterns() {
    string line;
    vector<string> patterns;

    cout << "Enter pattern or comma-separated patterns: ";
    getline(cin, line);

    stringstream stream(line);
    string pattern;

    while (getline(stream, pattern, ',')) {
        pattern = trim(pattern);
        if (!pattern.empty()) {
            patterns.push_back(pattern);
        }
    }

    return patterns;
}

bool hasText() {
    if (textContent.empty()) {
        cout << "No text is loaded. Please load a file or enter text manually first.\n";
        return false;
    }

    return true;
}

bool hasOverlappingMatches(const vector<int>& matches, int patternLength) {
    for (int i = 1; i < static_cast<int>(matches.size()); i++) {
        if (matches[i] < matches[i - 1] + patternLength) {
            return true;
        }
    }

    return false;
}

void printHighlightedText(const string& pattern, const vector<int>& matches) {
    if (matches.empty()) {
        cout << "Highlighted text:\n" << textContent << "\n";
        return;
    }

    int patternLength = static_cast<int>(pattern.size());

    if (hasOverlappingMatches(matches, patternLength)) {
        cout << "Highlighted text for overlapping matches:\n";

        for (int match : matches) {
            cout << textContent.substr(0, match);
            cout << "[" << textContent.substr(match, patternLength) << "]";
            cout << textContent.substr(match + patternLength) << "\n";
        }

        return;
    }

    cout << "Highlighted text:\n";

    int current = 0;
    for (int match : matches) {
        cout << textContent.substr(current, match - current);
        cout << "[" << textContent.substr(match, patternLength) << "]";
        current = match + patternLength;
    }

    cout << textContent.substr(current) << "\n";
}

void displayResult(const SearchResult& result) {
    cout << "\nAlgorithm: " << result.algorithm << "\n";
    cout << "Pattern: " << result.pattern << "\n";

    if (result.matches.empty()) {
        cout << "No match found.\n";
    } else {
        for (int index : result.matches) {
            cout << "Match at index: " << index << "\n";
        }
    }

    printHighlightedText(result.pattern, result.matches);
    lastStatistics = result;
    printStatistics();
}

SearchResult boyerMooreRun(const string& pattern) {
    SearchResult result;
    result.algorithm = "Boyer-Moore";
    result.pattern = pattern;

    auto startTime = chrono::high_resolution_clock::now();

    int n = static_cast<int>(textContent.size());
    int m = static_cast<int>(pattern.size());

    if (m == 0 || n < m) {
        auto endTime = chrono::high_resolution_clock::now();
        result.executionTime = chrono::duration<double, milli>(endTime - startTime).count();
        return result;
    }

    vector<int> badCharacter(256, -1);

    for (int i = 0; i < m; i++) {
        badCharacter[static_cast<unsigned char>(pattern[i])] = i;
    }

    int shift = 0;

    while (shift <= n - m) {
        int j = m - 1;

        while (j >= 0) {
            result.comparisons++;
            if (pattern[j] != textContent[shift + j]) {
                break;
            }
            j--;
        }

        if (j < 0) {
            result.matches.push_back(shift);
            shift++;
        } else {
            int badIndex = badCharacter[static_cast<unsigned char>(textContent[shift + j])];
            shift += max(1, j - badIndex);
        }
    }

    auto endTime = chrono::high_resolution_clock::now();
    result.executionTime = chrono::duration<double, milli>(endTime - startTime).count();

    return result;
}

SearchResult rabinKarpRun(const string& pattern) {
    SearchResult result;
    result.algorithm = "Rabin-Karp";
    result.pattern = pattern;

    auto startTime = chrono::high_resolution_clock::now();

    const long long base = 256;
    const long long mod = 1000000007;

    int n = static_cast<int>(textContent.size());
    int m = static_cast<int>(pattern.size());

    if (m == 0 || n < m) {
        auto endTime = chrono::high_resolution_clock::now();
        result.executionTime = chrono::duration<double, milli>(endTime - startTime).count();
        return result;
    }

    long long patternHash = 0;
    long long windowHash = 0;
    long long highestPower = 1;

    for (int i = 0; i < m - 1; i++) {
        highestPower = (highestPower * base) % mod;
    }

    for (int i = 0; i < m; i++) {
        patternHash = (patternHash * base + static_cast<unsigned char>(pattern[i])) % mod;
        windowHash = (windowHash * base + static_cast<unsigned char>(textContent[i])) % mod;
    }

    for (int i = 0; i <= n - m; i++) {
        result.comparisons++;

        if (patternHash == windowHash) {
            int j = 0;

            while (j < m) {
                result.comparisons++;
                if (textContent[i + j] != pattern[j]) {
                    break;
                }
                j++;
            }

            if (j == m) {
                result.matches.push_back(i);
            }
        }

        if (i < n - m) {
            long long leftValue = static_cast<unsigned char>(textContent[i]) * highestPower;
            windowHash = (windowHash - leftValue % mod + mod) % mod;
            windowHash = (windowHash * base + static_cast<unsigned char>(textContent[i + m])) % mod;
        }
    }

    auto endTime = chrono::high_resolution_clock::now();
    result.executionTime = chrono::duration<double, milli>(endTime - startTime).count();

    return result;
}

void loadFile() {
    string filename;

    cout << "Enter file name: ";
    getline(cin, filename);

    ifstream file(filename);

    if (!file) {
        cout << "Could not open file.\n";
        return;
    }

    stringstream buffer;
    buffer << file.rdbuf();
    textContent = buffer.str();

    cout << "File loaded successfully.\n";
    cout << "Characters loaded: " << textContent.size() << "\n";
}

void manualInput() {
    string line;
    stringstream buffer;

    cout << "Enter text. Type END on a new line when finished.\n";

    while (getline(cin, line)) {
        if (line == "END") {
            break;
        }
        buffer << line << "\n";
    }

    textContent = buffer.str();

    if (!textContent.empty() && textContent.back() == '\n') {
        textContent.pop_back();
    }

    cout << "Text saved successfully.\n";
    cout << "Characters loaded: " << textContent.size() << "\n";
}

void boyerMooreSearch() {
    if (!hasText()) {
        return;
    }

    vector<string> patterns = readPatterns();

    if (patterns.empty()) {
        cout << "No valid pattern was entered.\n";
        return;
    }

    for (const string& pattern : patterns) {
        SearchResult result = boyerMooreRun(pattern);
        displayResult(result);
    }
}

void rabinKarpSearch() {
    if (!hasText()) {
        return;
    }

    vector<string> patterns = readPatterns();

    if (patterns.empty()) {
        cout << "No valid pattern was entered.\n";
        return;
    }

    for (const string& pattern : patterns) {
        SearchResult result = rabinKarpRun(pattern);
        displayResult(result);
    }
}

void compareAlgorithms() {
    if (!hasText()) {
        return;
    }

    vector<string> patterns = readPatterns();

    if (patterns.empty()) {
        cout << "No valid pattern was entered.\n";
        return;
    }

    cout << "\nComparison Results\n";
    cout << left << setw(18) << "Pattern"
         << setw(18) << "Algorithm"
         << setw(14) << "Matches"
         << setw(16) << "Comparisons"
         << "Time(ms)\n";

    for (const string& pattern : patterns) {
        SearchResult boyer = boyerMooreRun(pattern);
        SearchResult rabin = rabinKarpRun(pattern);

        cout << left << setw(18) << pattern
             << setw(18) << boyer.algorithm
             << setw(14) << boyer.matches.size()
             << setw(16) << boyer.comparisons
             << fixed << setprecision(4) << boyer.executionTime << "\n";

        cout << left << setw(18) << pattern
             << setw(18) << rabin.algorithm
             << setw(14) << rabin.matches.size()
             << setw(16) << rabin.comparisons
             << fixed << setprecision(4) << rabin.executionTime << "\n";
    }
}

void printStatistics() {
    cout << "\nStatistics\n";
    cout << "Algorithm used: " << lastStatistics.algorithm << "\n";
    cout << "Number of comparisons: " << lastStatistics.comparisons << "\n";
    cout << "Number of matches: " << lastStatistics.matches.size() << "\n";
    cout << "Execution time (ms): " << fixed << setprecision(4) << lastStatistics.executionTime << "\n";
}

int main() {
    int choice = 0;

    cout << "Assignment 4: String Processing\n";
    cout << "Name: Malak Satour\n";
    cout << "ID: 900241965\n";

    do {
        cout << "\n1. Load Text File\n";
        cout << "2. Enter Text Manually\n";
        cout << "3. Search Using Boyer-Moore\n";
        cout << "4. Search Using Rabin-Karp\n";
        cout << "5. Compare Algorithms\n";
        cout << "6. Exit\n";
        cout << "Enter your choice: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid choice.\n";
            continue;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
            case 1:
                loadFile();
                break;
            case 2:
                manualInput();
                break;
            case 3:
                boyerMooreSearch();
                break;
            case 4:
                rabinKarpSearch();
                break;
            case 5:
                compareAlgorithms();
                break;
            case 6:
                cout << "Goodbye.\n";
                break;
            default:
                cout << "Invalid choice.\n";
        }
    } while (choice != 6);

    return 0;
}
