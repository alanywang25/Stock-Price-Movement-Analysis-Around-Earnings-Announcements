#include <iostream>
#include <string>
#include <limits>
#include <sys/stat.h>
#include <cerrno>
#include <cstring>
#include <unordered_map>
#include <map>
#include "include/Stock.h"
#include "include/Utils.h"

using namespace std;
using namespace fre;

// Forward declarations for global variables
extern unordered_map<string, Stock*> stock_list;
extern int N_window;

// Helper function to create output directory and generate output file paths
string MakeOutputPath(const string& filename)
{
    const string outputDir = "output";
    if (mkdir(outputDir.c_str(), 0755) != 0 && errno != EEXIST) {
        cerr << "Warning: unable to create output directory '" << outputDir
             << "': " << strerror(errno) << "\n";
    }
    return outputDir + "/" + filename;
}

bool ReadAndValidateN(int& N_out) {
    // Read N from stdin and validate 30 <= N <= 60. Returns true on success and
    // writes the value to N_out
    int N = 0;
    cout << "Enter N (must satisfy 30 <= N <= 60): ";
    if (!(cin >> N)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return false;
    }
    if (N < 30 || N > 60) {
        cout << "Out of range (you entered " << N << ").\n";
        return false;
    }
    N_out = N;
    cout << "N accepted. Will use a window of 2N+2 = "
              << (2 * N + 2) << " prices ("
              << (2 * N + 1) << " daily returns).\n";
    return true;
}

void change_N()
{
    // After EODMarketData::run_for_efficency() every Stock's adjustedClose is 
    //     [ 61 prices BEFORE day-0 ][ day-0 price ][ 60 prices AFTER day-0 ]
    //          (day-0 = first trading day on or after announcementDate)
    
    // For the user-chosen N_window (30..60) we want adjustedClose_windowed
    // to hold exactly 2*N_window + 2 entries laid out as:
    //     [ (N_window + 1) before ][ day-0 ][ N_window after ]

    const size_t needed = static_cast<size_t>(2 * N_window + 2);
    const size_t skip   = static_cast<size_t>(60 - N_window);

    size_t windowed = 0;
    size_t skippedNoData = 0;

    for (auto& kv : stock_list) {
        Stock* s = kv.second;
        if (s == nullptr) continue;

        // Make change_N safely re-runnable when the user picks option 1
        // again with a different N
        s->adjustedClose_windowed.clear();
        s->dailyReturns.clear();
        s->cumulativeReturns.clear();
        s->iwvDailyReturns.clear();

        const auto& window = s->adjustedClose;

        // The trimmer leaves either 0 or 122 entries; bail out if we
        // can't carve out the requested sub-window
        if (window.size() < needed) {
            ++skippedNoData;
            continue;
        }

        // std::map has no random-access iterators -- use std::advance
        auto it = window.begin();
        std::advance(it, skip);
        for (size_t i = 0; i < needed && it != window.end(); ++i, ++it) {
            s->adjustedClose_windowed.insert(
                s->adjustedClose_windowed.end(),
                std::make_pair(it->first, it->second));
        }
        ++windowed;
    }

    cout << "[change_N] N=" << N_window
         << "  -> built " << needed << "-entry adjustedClose_windowed for "
         << windowed << " stock(s); skipped " << skippedNoData
         << " (no/short price history).\n";
}
