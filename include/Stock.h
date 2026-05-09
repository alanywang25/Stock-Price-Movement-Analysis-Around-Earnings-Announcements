#pragma once

#include <string>
#include <vector>
#include <numeric>
#include <iomanip>
#include <iostream>
#include <map>
#include "Group.h"
#include "LinearAlgebra.h"


namespace fre
{

class Stock {
public:
    std::string symbol;
    std::string sector;

    // ---- earnings announcement (Russell3000EarningsAnnouncements.csv) ----
    std::string announcementDate;
    std::string periodEnding;
    double      estimatedEPS  = 0.0;
    double      reportedEPS   = 0.0;
    double      surprise      = 0.0;
    double      surprisePct   = 0.0;
    bool        hasEarnings   = false;   // Checks if we found the earning info in the Russell3000EarningsAnnouncements.csv
    bool        fetched       = false;
    // After EODMarketData::trim_to_121_day_window() this map holds either
    // 0 entries (history dropped because the stock didn't have enough
    // trading days around its announcement) or exactly 2 * 60 + 2 = 122
    // entries: [61 prices BEFORE day-0][day-0 price][60 prices AFTER day-0].
    // (Day-0 = first trading day on or after announcementDate.)
    std::map<std::string, double> adjustedClose;

    std::map<std::string, double> adjustedClose_windowed;
    std::vector<double> dailyReturns;       // R_it = log(P_t / P_{t-1})
    std::vector<double> cumulativeReturns;
    std::vector<double> iwvDailyReturns;
    std::vector<double> AR;

    // ---- grouping --------------------------------------------------------------
    Group group = Group::UNCLASSIFIED; 

    void compute_AR()
    {
        AR.clear();

        if (dailyReturns.empty() || iwvDailyReturns.empty())
            return;

        if (dailyReturns.size() != iwvDailyReturns.size())
            return;

        AR = dailyReturns - iwvDailyReturns;
    }
};


// Industry, do not think of this as group - (beat miss meet)
class Sector {
public:
    std::string name;
    int total    = 0;   // total # of stocks in the sector before exclusion sector(R5)
    int retained = 0;   // total # of stocks after in the sector exclusion
    int excluded = 0;   // total # of stocks excluded
    int beatCount = 0;
    int meetCount = 0;
    int missCount = 0;

    std::vector<Stock*> stocks;   // sort can be used in vector anyway
};


} // namespace fre