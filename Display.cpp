#include <iostream>
#include <iomanip>
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <unordered_map>
#include "include/Stock.h"
#include "include/Display.h"
#include "include/ResultMatrix.h"

using namespace std;
using namespace fre;

// Forward declarations for global variables
extern unordered_map<string, Stock*> stock_list;
extern map<string, Sector> sector_map;
extern map<string, Stock*> beatGroup;
extern map<string, Stock*> meetGroup;
extern map<string, Stock*> missGroup;
extern int N_window;
// Group_name and result_matrix are declared in ResultMatrix.h

// Helper function to display a single stock's profile and price history
void DisplayStockInfo(const string& symbol) {

    auto it = stock_list.find(symbol);
    if (it == stock_list.end()) {
        cout << "Stock '" << symbol << "' not found!" << endl;
        return;
    }
    if (!it -> second->fetched){
        cout << "Stock '" << symbol << "' not fetched yet, please wait!" << endl;
        return;
    }

    const Stock* s = it->second;

    cout << fixed << setprecision(4);

    cout <<endl;
    cout << "--- Stock profile --- "<<endl;
    cout << left << setw(22) << "Field" << "Value" << endl;
    cout << string(42, '-') <<endl;

    cout << left << setw(22) << "Symbol" << s->symbol <<endl;
    cout << left << setw(22) << "Sector"<< s->sector <<endl;
    cout << left << setw(22) << "Group"<< groupToString(s->group) <<endl;
    cout << left << setw(22) << "Announcement Date" << s->announcementDate <<endl;
    cout << left << setw(22) << "Period Ending" << s->periodEnding <<endl;
    cout << left << setw(22) << "Estimated EPS" << s->estimatedEPS <<endl;
    cout << left << setw(22) << "Reported EPS" << s->reportedEPS <<endl;
    cout << left << setw(22) << "Surprise"  << s->surprise <<endl;
    cout << left << setw(22) << "Surprise %"        << s->surprisePct <<endl;

    if (s->adjustedClose.empty()) {
        if (s->adjustedClose_windowed.empty()) {
            cout << "\n(No price history loaded -- pick option 1 first to "
                 << "fetch market data and choose N.)\n";
        } else {
            cout << "\n(Raw price history present but adjustedClose_windowed "
                 << "is empty -- pick option 1 to choose N first.)\n";
        }
        return;
    }

    cout << endl;
    cout << "--- Price history (event window, N=" << N_window << ") ---" << endl;
    cout << right << setw(12) << "Date" << setw(8) << "Day(t)"
         << setw(14) << "AdjClose" << setw(16) << "CumReturn" << endl;
    cout << string(50, '-') << endl;

    size_t i = 0;
    for (const auto& kv : s->adjustedClose_windowed) {
        // adjustedClose_windowed layout: [N+1 before][day-0][N after]
        // => day(t) for row i is i - (N_window + 1)
        const int day = static_cast<int>(i) - (N_window + 1);

        cout << right << setw(12) << kv.first
             << setw(8)  << day
             << setw(14) << kv.second;

        // dailyReturns / cumulativeReturns have one fewer element than the
        // price window (no return on the very first day)
        if (i == 0) {
            cout << setw(16) << "N/A";
        } else if ((i - 1) < s->cumulativeReturns.size()) {
            cout << setw(16) << s->cumulativeReturns[i - 1];
        } else {
            cout << setw(16) << "N/A";
        }

        cout << endl;
        ++i;
    }
}

// Helper function to display the list of stocks in a group and the bootstrapped statistics for that group
void DisplayGroupInfo(const string& groupStr) {
    Group group = stringToGroup(groupStr);
    if (group == Group::UNCLASSIFIED) {
        cout << "Invalid group '" << groupStr << "'. Use Beat, Meet, or Miss.\n";
        return;
    }
    const string gname = groupToString(group);

    // Pick the matching group map (declared globally above).
    const map<string, Stock*>* groupMap = nullptr;
    if (group == Group::Beat)      groupMap = &beatGroup;
    else if (group == Group::Meet) groupMap = &meetGroup;
    else                           groupMap = &missGroup;

    cout << "\n--- Group: " << gname
         << "  (" << groupMap->size() << " stocks) ---\n";

    // List the tickers belonging to this group, 8 per row.
    int count = 0;
    for (const auto& kv : *groupMap) {
        cout << left << setw(8) << kv.first;
        if (++count % 8 == 0) cout << endl;
    }
    if (count % 8 != 0) cout << endl;

    // ---- Pull the bootstrapped statistics for this group from result_matrix ----
    const int g = group_index_of(gname);
    if (!result_ready_for(g)) {
        cout << "\n[Statistics not yet available — please run the data "
                "retrieval / bootstrap step (menu option 1) first.]\n";
        return;
    }

    const vector<double>& aar      = result_matrix[g][STAT_E_AAR];
    const vector<double>& aarStd   = result_matrix[g][STAT_AAR_STD];
    const vector<double>& caar     = result_matrix[g][STAT_E_CAAR];
    const vector<double>& caarStd  = result_matrix[g][STAT_CAAR_STD];
    const vector<double>& ciLoAar  = result_matrix[g][STAT_CI_LOW_AAR];
    const vector<double>& ciHiAar  = result_matrix[g][STAT_CI_HIGH_AAR];
    const vector<double>& ciLoCaar = result_matrix[g][STAT_CI_LOW_CAAR];
    const vector<double>& ciHiCaar = result_matrix[g][STAT_CI_HIGH_CAAR];

    if (aar.empty()     || aarStd.empty()  || caar.empty()     || caarStd.empty() ||
        ciLoAar.empty() || ciHiAar.empty() || ciLoCaar.empty() || ciHiCaar.empty()) {
        cout << "\n[Statistics not yet available — please run the data "
                "retrieval / bootstrap step (menu option 1) first.]\n";
        return;
    }

    const size_t nDays = aar.size();
    if (aarStd.size()  != nDays || caar.size()     != nDays || caarStd.size()  != nDays ||
        ciLoAar.size() != nDays || ciHiAar.size()  != nDays ||
        ciLoCaar.size()!= nDays || ciHiCaar.size() != nDays) {
        cout << "\n[Internal error: statistic vectors have inconsistent sizes.]\n";
        return;
    }

    // Event-window days run from -N+1 to +N (2N days total) per the spec
    const int startDay = -static_cast<int>(nDays) / 2;

    // ---- AAR significance table ----
    cout << "\n=== AAR(t) Significance Table — Group: "
         << groupToString(group) << " ===\n";
    cout << left
         << setw(8)  << "Day(t)"
         << setw(16) << "E[AAR(t)]"
         << setw(16) << "AAR-STD(t)"
         << setw(12) << "t-stat"
         << setw(16) << "95% CI Lower"
         << setw(16) << "95% CI Upper"
         << "\n";
    cout << string(84, '-') << "\n";

    cout << fixed << setprecision(6);
    for (size_t i = 0; i < nDays; ++i) {
        const int    day  = startDay + static_cast<int>(i);
        const double mean = aar[i];
        const double sd   = aarStd[i];
        const double tval = (sd > 0.0) ? mean / sd : 0.0;

        cout << left
             << setw(8)  << day
             << setw(16) << mean
             << setw(16) << sd
             << setw(12) << tval
             << setw(16) << ciLoAar[i]
             << setw(16) << ciHiAar[i]
             << "\n";
    }

    // ---- CAAR significance table ----
    cout << "\n=== CAAR(t) Significance Table — Group: "
         << groupToString(group) << " ===\n";
    cout << left
         << setw(8)  << "Day(t)"
         << setw(16) << "E[CAAR(t)]"
         << setw(16) << "CAAR-STD(t)"
         << setw(12) << "t-stat"
         << setw(16) << "95% CI Lower"
         << setw(16) << "95% CI Upper"
         << "\n";
    cout << string(84, '-') << "\n";

    for (size_t i = 0; i < nDays; ++i) {
        const int    day  = startDay + static_cast<int>(i);
        const double mean = caar[i];
        const double sd   = caarStd[i];
        const double tval = (sd > 0.0) ? mean / sd : 0.0;

        cout << left
             << setw(8)  << day
             << setw(16) << mean
             << setw(16) << sd
             << setw(12) << tval
             << setw(16) << ciLoCaar[i]
             << setw(16) << ciHiCaar[i]
             << "\n";
    }

    cout.unsetf(ios::fixed);
    cout << setprecision(6);
}

// Helper function to display the sector breakdown table, including counts of stocks in each sector and their group classifications
void DisplaySectorSummary() {
    cout << "\n--- Sector breakdown ---\n";
    cout << left << setw(28) << "Sector"
         << right << setw(7) << "Total" << setw(9) << "Retain"
         << setw(8) << "Excl" << setw(7) << "Beat"
         << setw(7) << "Meet" << setw(7) << "Miss" <<endl;

    long sumTotal = 0;
    long sumRetained = 0;
    long sumExcluded = 0;
    long sumBeat = 0;
    long sumMeet = 0;
    long sumMiss = 0;

    for (auto& kv : sector_map) {
        const Sector& sec = kv.second;

        sumTotal += sec.total;
        sumRetained += sec.retained;
        sumExcluded += sec.excluded;
        sumBeat += sec.beatCount;
        sumMeet += sec.meetCount;
        sumMiss += sec.missCount;

        cout << left << setw(28) << kv.first
             << right << setw(7) << sec.total << setw(9) << sec.retained
             << setw(8) << sec.excluded << setw(7) << sec.beatCount
             << setw(7) << sec.meetCount << setw(7) << sec.missCount <<endl;
    }

    cout << left << setw(28) << "ALL"
         << right << setw(7) << sumTotal << setw(9) << sumRetained
         << setw(8) << sumExcluded << setw(7) << sumBeat
         << setw(7) << sumMeet << setw(7) << sumMiss <<endl;
}

void DisplayStocksBySector(const string& sector) {
    // strip leading and trailing whitespace, then lowercase for comparison
    const auto ltrim = [](const string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        return (start == string::npos) ? "" : s.substr(start);
    };
    const auto rtrim = [](const string& s) {
        size_t end = s.find_last_not_of(" \t\r\n");
        return (end == string::npos) ? "" : s.substr(0, end + 1);
    };
    string trimmed = rtrim(ltrim(sector));

    string inputLower = trimmed;
    transform(inputLower.begin(), inputLower.end(), inputLower.begin(), ::tolower);

    string matchedKey;
    for (const auto& kv : sector_map) {
        string keyLower = kv.first;
        transform(keyLower.begin(), keyLower.end(), keyLower.begin(), ::tolower);
        if (keyLower == inputLower) {
            matchedKey = kv.first;
            break;
        }
    }

    if (matchedKey.empty()) {
        cout << "Sector '" << trimmed << "' not found.\n\n";
        cout << "Available sectors:\n";
        for (const auto& kv : sector_map)
            cout << "  " << kv.first << "\n";
        return;
    }

    auto secIt = sector_map.find(matchedKey);

    const Sector& sec = secIt->second;
    cout << "\n--- Sector: " << matchedKey << " ---\n";
    cout << "Total: " << sec.total << "  Retained: " << sec.retained
         << "  Excluded: " << sec.excluded << "\n\n";

    cout << fixed << setprecision(4);
    cout << left
         << setw(10) << "Symbol"
         << setw(14) << "Group"
         << setw(12) << "Surprise"
         << setw(12) << "Surp%"
         << "Ann.Date\n";
    cout << string(60, '-') << "\n";

    for (const Stock* s : sec.stocks) {
        if (!s) continue;
        cout << left
             << setw(10) << s->symbol
             << setw(14) << groupToString(s->group)
             << setw(12) << s->surprise
             << setw(12) << s->surprisePct
             << s->announcementDate << "\n";
    }
}
