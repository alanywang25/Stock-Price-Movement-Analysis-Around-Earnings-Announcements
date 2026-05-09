#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <unordered_map>
#include <cmath>
#include "include/Stock.h"
#include "include/LinearAlgebra.h"
#include "include/Gnuplot.h"
#include "include/Visualization.h"
#include "include/ResultMatrix.h"

using namespace std;
using namespace fre;

// Forward declarations for global variables
extern unordered_map<string, Stock*> stock_list;
extern int N_window;
// Group_name and result_matrix are declared in ResultMatrix.h

namespace {

// Pull one statistic vector for a group out of result_matrix.  Returns an
// empty vector when either the group is unknown or the bootstrap has not
// produced numbers for it yet.
const Vector& StatFor(const string& gname, int stat) {
    static const Vector empty;
    const int g = group_index_of(gname);
    if (g < 0) return empty;
    if (static_cast<int>(result_matrix.size()) <= g) return empty;
    if (static_cast<int>(result_matrix[g].size()) <= stat) return empty;
    return result_matrix[g][stat];
}

} // namespace

Vector BuildCAARFromGroup(const map<string, Stock*>& groupMap)
{
    const size_t expectedSize = static_cast<size_t>(2 * N_window + 1);
    Vector aar(expectedSize, 0.0);
    size_t validStocks = 0;

    for (const auto& kv : groupMap) {
        const Stock* stock = kv.second;
        if (stock == nullptr) continue;
        if (stock->dailyReturns.size() != expectedSize ||
            stock->iwvDailyReturns.size() != expectedSize) {
            continue;
        }

        for (size_t i = 0; i < expectedSize; ++i) {
            aar[i] += stock->dailyReturns[i] - stock->iwvDailyReturns[i];
        }
        ++validStocks;
    }

    if (validStocks == 0) {
        return {};
    }

    for (double& value : aar) {
        value /= static_cast<double>(validStocks);
    }

    return cumsum(aar);
}

bool PlotCAARWithGnuplot()
{
    const size_t expectedSize = static_cast<size_t>(2 * N_window + 1);

    Vector xData(expectedSize, 0.0);
    for (size_t i = 0; i < expectedSize; ++i) {
        xData[i] = static_cast<double>(static_cast<int>(i) - N_window);
    }

    Vector beatCAAR = StatFor("Beat", STAT_E_CAAR);
    Vector meetCAAR = StatFor("Meet", STAT_E_CAAR);
    Vector missCAAR = StatFor("Miss", STAT_E_CAAR);

    if (beatCAAR.empty() || meetCAAR.empty() || missCAAR.empty()) {
        cout << "CAAR data is not ready. Choose option 1 first to set N and "
             << "compute stock / benchmark returns.\n";
        return false;
    }

    vector<vector<double>> yData;
    yData.push_back(beatCAAR);
    yData.push_back(meetCAAR);
    yData.push_back(missCAAR);

    vector<string> seriesNames;
    seriesNames.push_back("Beat");
    seriesNames.push_back("Meet");
    seriesNames.push_back("Miss");

    Gnuplot plotter("Expected CAAR(t) Around Earnings Announcements",
                    "Event Day t",
                    "CAAR",
                    xData,
                    yData,
                    seriesNames);
    return plotter.plot();
}

bool PlotAARWithGnuplot()
{
    const size_t expectedSize = static_cast<size_t>(2 * N_window + 1);

    Vector xData(expectedSize, 0.0);
    for (size_t i = 0; i < expectedSize; ++i) {
        xData[i] = static_cast<double>(static_cast<int>(i) - N_window);
    }

    Vector beatAAR = StatFor("Beat", STAT_E_AAR);
    Vector meetAAR = StatFor("Meet", STAT_E_AAR);
    Vector missAAR = StatFor("Miss", STAT_E_AAR);

    if (beatAAR.empty() || meetAAR.empty() || missAAR.empty()) {
        cout << "AAR data is not ready. Choose option 1 first to set N and "
             << "compute stock / benchmark returns.\n";
        return false;
    }

    vector<vector<double>> yData;
    yData.push_back(beatAAR);
    yData.push_back(meetAAR);
    yData.push_back(missAAR);

    vector<string> seriesNames;
    seriesNames.push_back("Beat");
    seriesNames.push_back("Meet");
    seriesNames.push_back("Miss");

    Gnuplot plotter("Expected AAR(t) Around Earnings Announcements",
                    "Event Day t",
                    "AAR",
                    xData,
                    yData,
                    seriesNames);
    return plotter.plot();
}

bool PlotAARSTDWithGnuplot()
{
    const size_t expectedSize = static_cast<size_t>(2 * N_window + 1);

    Vector xData(expectedSize, 0.0);
    for (size_t i = 0; i < expectedSize; ++i) {
        xData[i] = static_cast<double>(static_cast<int>(i) - N_window);
    }

    Vector beatAARSTD = StatFor("Beat", STAT_AAR_STD);
    Vector meetAARSTD = StatFor("Meet", STAT_AAR_STD);
    Vector missAARSTD = StatFor("Miss", STAT_AAR_STD);

    if (beatAARSTD.empty() || meetAARSTD.empty() || missAARSTD.empty()) {
        cout << "AAR_STD data is not ready. Choose option 1 first to set N and "
             << "compute stock / benchmark returns.\n";
        return false;
    }

    vector<vector<double>> yData;
    yData.push_back(beatAARSTD);
    yData.push_back(meetAARSTD);
    yData.push_back(missAARSTD);

    vector<string> seriesNames;
    seriesNames.push_back("Beat");
    seriesNames.push_back("Meet");
    seriesNames.push_back("Miss");

    Gnuplot plotter("AAR Standard Deviation Around Earnings Announcements",
                    "Event Day t",
                    "AAR_STD",
                    xData,
                    yData,
                    seriesNames);
    return plotter.plot();
}

bool PlotCAARSTDWithGnuplot()
{
    const size_t expectedSize = static_cast<size_t>(2 * N_window + 1);

    Vector xData(expectedSize, 0.0);
    for (size_t i = 0; i < expectedSize; ++i) {
        xData[i] = static_cast<double>(static_cast<int>(i) - N_window);
    }

    Vector beatCAARSTD = StatFor("Beat", STAT_CAAR_STD);
    Vector meetCAARSTD = StatFor("Meet", STAT_CAAR_STD);
    Vector missCAARSTD = StatFor("Miss", STAT_CAAR_STD);

    if (beatCAARSTD.empty() || meetCAARSTD.empty() || missCAARSTD.empty()) {
        cout << "CAAR_STD data is not ready. Choose option 1 first to set N and "
             << "compute stock / benchmark returns.\n";
        return false;
    }

    vector<vector<double>> yData;
    yData.push_back(beatCAARSTD);
    yData.push_back(meetCAARSTD);
    yData.push_back(missCAARSTD);

    vector<string> seriesNames;
    seriesNames.push_back("Beat");
    seriesNames.push_back("Meet");
    seriesNames.push_back("Miss");

    Gnuplot plotter("CAAR Standard Deviation Around Earnings Announcements",
                    "Event Day t",
                    "CAAR_STD",
                    xData,
                    yData,
                    seriesNames);
    return plotter.plot();
}

bool PlotStockARWithGnuplot(const string& symbol) {
    auto it = stock_list.find(symbol);
    if (it == stock_list.end()) {
        cout << "Stock '" << symbol << "' not found!\n";
        return false;
    }

    const Stock* s = it->second;

    if (s->AR.empty() || s->dailyReturns.empty()) {
        cout << "Return data not available for " << symbol
             << ". Run option 1 first.\n";
        return false;
    }

    const size_t T = s->AR.size();
    Vector xData(T);
    for (size_t i = 0; i < T; ++i)
        xData[i] = static_cast<double>(static_cast<int>(i) - N_window);

    vector<vector<double>> yData = { s->AR, s->dailyReturns, s->iwvDailyReturns };
    vector<string> seriesNames   = { symbol + " AR",
                                     symbol + " Return",
                                     "IWV Return" };

    Gnuplot plotter(
        "Returns for " + symbol + " (" + groupToString(s->group) + ") Around Earnings Announcement",
        "Event Day t",
        "Return",
        xData, yData, seriesNames
    );
    return plotter.plot();
}
