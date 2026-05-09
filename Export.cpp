#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <map>
#include <string>
#include <unordered_map>
#include "include/Stock.h"
#include "include/Export.h"
#include "include/Utils.h"
#include "include/ResultMatrix.h"

using namespace std;
using namespace fre;

// Forward declarations for global variables
extern unordered_map<string, Stock*> stock_list;
extern int N_window;

extern vector<vector<vector<double>>> result_matrix;
// Group_name and result_matrix are declared in ResultMatrix.h

void ExportBootstrapToCSV() {
    const int gBeat = group_index_of("Beat");
    if (!result_ready_for(gBeat)) {
        cout << "Bootstrap data not ready. Run option 1 first.\n";
        return;
    }

    for (const string& gname : Group_name) {
        const int g = group_index_of(gname);
        if (!result_ready_for(g)) {
            cout << "Skipping " << gname << ": no bootstrap results.\n";
            continue;
        }

        const string filename = MakeOutputPath(gname + "_bootstrap_results.csv");
        ofstream out(filename);
        if (!out.is_open()) {
            cout << "Failed to create " << filename << "\n";
            continue;
        }

        out << "Day(t),E_AAR,AAR_STD,t_stat_AAR,CI_Low_AAR,CI_High_AAR,"
               "E_CAAR,CAAR_STD,t_stat_CAAR,CI_Low_CAAR,CI_High_CAAR\n";

        const vector<double>& aar      = result_matrix[g][STAT_E_AAR];
        const vector<double>& aarStd   = result_matrix[g][STAT_AAR_STD];
        const vector<double>& caar     = result_matrix[g][STAT_E_CAAR];
        const vector<double>& caarStd  = result_matrix[g][STAT_CAAR_STD];
        const vector<double>& ciLoAar  = result_matrix[g][STAT_CI_LOW_AAR];
        const vector<double>& ciHiAar  = result_matrix[g][STAT_CI_HIGH_AAR];
        const vector<double>& ciLoCaar = result_matrix[g][STAT_CI_LOW_CAAR];
        const vector<double>& ciHiCaar = result_matrix[g][STAT_CI_HIGH_CAAR];

        const int T        = static_cast<int>(aar.size());
        const int startDay = -N_window;

        out << fixed << setprecision(8);
        for (int i = 0; i < T; ++i) {
            const int    day   = startDay + i;
            const double aarT  = (aarStd[i]  > 0.0) ? aar[i]  / aarStd[i]  : 0.0;
            const double caarT = (caarStd[i] > 0.0) ? caar[i] / caarStd[i] : 0.0;
            out << day
                << "," << aar[i]  << "," << aarStd[i]
                << "," << aarT
                << "," << ciLoAar[i]
                << "," << ciHiAar[i]
                << "," << caar[i] << "," << caarStd[i]
                << "," << caarT
                << "," << ciLoCaar[i]
                << "," << ciHiCaar[i]
                << "\n";
        }
        cout << "Exported " << filename << "\n";
    }
    cout << "All three group CSV files written to current directory.\n";
}

void ExportStockToCSV(const string& symbol) {
    auto it = stock_list.find(symbol);
    if (it == stock_list.end()) {
        cout << "Stock '" << symbol << "' not found!\n";
        return;
    }

    const Stock* s = it->second;

    if (s->adjustedClose_windowed.empty()) {
        cout << "No windowed price data for " << symbol
             << ". Run option 1 first.\n";
        return;
    }

    const string filename = MakeOutputPath(symbol + "_data.csv");
    ofstream out(filename);
    if (!out.is_open()) {
        cout << "Failed to create " << filename << "\n";
        return;
    }

    out << "Date,Day(t),AdjClose,DailyReturn,CumReturn,IWV_Return,AR\n";
    out << fixed << setprecision(8);

    size_t i = 0;
    for (const auto& kv : s->adjustedClose_windowed) {
        const int day = static_cast<int>(i) - (N_window + 1);
        out << kv.first << "," << day << "," << kv.second;

        if (i > 0) {
            const size_t idx = i - 1;
            out << "," << (idx < s->dailyReturns.size()      ? s->dailyReturns[idx]      : 0.0);
            out << "," << (idx < s->cumulativeReturns.size() ? s->cumulativeReturns[idx] : 0.0);
            out << "," << (idx < s->iwvDailyReturns.size()   ? s->iwvDailyReturns[idx]   : 0.0);
            out << "," << (idx < s->AR.size()                ? s->AR[idx]                : 0.0);
        } else {
            out << ",,,,";
        }
        out << "\n";
        ++i;
    }

    cout << "Exported " << s->adjustedClose_windowed.size()
         << " rows to " << filename << "\n";
}
