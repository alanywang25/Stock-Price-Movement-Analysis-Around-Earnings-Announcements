#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <map>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include "include/Stock.h"
#include "include/DataLoader.h"

using namespace std;
using namespace fre;

// Forward declarations for global variables
extern unordered_map<string, Stock*> stock_list;
extern map<string, Sector> sector_map;
extern map<string, Stock*> beatGroup;
extern map<string, Stock*> meetGroup;
extern map<string, Stock*> missGroup;
extern string earliest_event_date;
extern string latest_event_date;

// Helper function to add (or subtract) a number of days to a date string in "YYYY-MM-DD" format
// Used to compute the fetch window for each stock's price history
void Step1_LoadETFHoldings(const string& etfCsvPath) {

    // Goal:
    //   Initialize two GLOBAL containers from iShares-Russell-3000-ETF_fund.csv:
    //
    //       stock_list[ticker]  -> Stock*    (stock name - initialize the stock class then put to stock_list)
    //       sector_map[sector]  -> Sector    (initialized all keys for sector_map)
    //
    // iShares-Russell-3000-ETF_fund.csv format: 
    //     Ticker, Name, Sector, Asset Class, Market Value, Weight (%), Notional Value, Quantity, Price, Location, Exchange, Currency
    //
    // we want the Ticker and the Sector, we want all stock class in the stock_list with sector filled and others ready to be filled
    // we want to have all the sectors in the pools in the sector_map ready to be used to fill out other data in future steps

    ifstream file(etfCsvPath);
    if (!file.is_open()) {
        cerr << "Step1: ERROR -- cannot open ETF holdings file '"
             << etfCsvPath << "'.\n";
        return;
    }

    string line;
    getline(file, line);   // skip header

    size_t loaded = 0;
    
    while (getline(file, line)) {
        if (line.empty()) continue;

        stringstream theLine(line);
        string symbol, Name, sector; 

        getline(theLine, symbol,',');
        getline(theLine, Name,',');
        getline(theLine, sector,',');

        if (symbol.empty()) continue;
        if (sector.empty()) sector = "Unknown";

        // Add the stock if we haven't seen it yet.
        if (stock_list.find(symbol) == stock_list.end()) {
            Stock* stock = new Stock();
            stock->symbol = symbol;
            stock->sector = sector;
            stock->group = Group::UNCLASSIFIED;
            stock_list[symbol] = stock;
            ++loaded;
            if (sector_map.find(sector) == sector_map.end()) {
                Sector newSector;
                newSector.name = sector;
                sector_map[sector] = newSector;
            }
        }
    }
    std::cout << "Step1: Loaded " << loaded << " stocks across "
              << sector_map.size() << " sectors from ETF holdings.\n";
}

void Step2_LoadEarningsAnnouncements(const string& earningsCsvPath) {

    // Goal:
    //   Read Russell3000EarningsAnnouncements.csv (7 columns):
    //     ticker, date, period_ending, estimate, reported, surprise, surprise%
    //
    //   For every row:
    //     - find the Stock in stock_list
    //     - if NOT found, create a synthetic Stock under sector "Unknown", after the Step1, we know we cant find the sector info about this stock
    //     - remember to mark the stock hasEarnings to true! so in the future if the excel is not reliable or some misterious bug, to make sure the
                // stock symbol is unique in the sector_map!
    //     - push the pointer into sector_map[sector].stocks exactly

    ifstream file(earningsCsvPath);
    if (!file.is_open()) {                                      
        cerr << "Step2: ERROR -- cannot open earnings file '"
             << earningsCsvPath << "'.\n";
        return;
    }

    string line;
    getline(file, line);  // skip header

    size_t loaded = 0;
    size_t unknownSector = 0;   // # of stocks that not mentioned in the iShares-Russell-3000-ETF_fund.csv, which means we don't know its sector

    while (getline(file, line)) {
        if (line.empty()) continue;

        stringstream theLine(line);
        string symbol, date, period_ending, estimate, reported, surprise, surprise_pct;

        getline(theLine, symbol,        ',');
        getline(theLine, date,          ',');
        getline(theLine, period_ending, ',');
        getline(theLine, estimate,      ',');
        getline(theLine, reported,      ',');
        getline(theLine, surprise,      ',');
        getline(theLine, surprise_pct,  ',');

        if (symbol.empty()) continue;

        Stock* stockPtr = nullptr;
        auto it = stock_list.find(symbol);

        if (it != stock_list.end()) {
            stockPtr = it->second;
        } else {
            // if not found in the stock_list, means not in iShares-Russell-3000-ETF_fund.csv, initialize one with group UNCLASSIFIED
            stockPtr = new Stock();
            stockPtr->symbol = symbol;
            stockPtr->sector = "Unknown";
            stockPtr->group = Group::UNCLASSIFIED;
            stock_list[symbol] = stockPtr;

            if (sector_map.find("Unknown") == sector_map.end()) {
                Sector sec;
                sec.name = "Unknown";
                sector_map["Unknown"] = sec;
            }
            ++unknownSector;
        }

        // skip the one we already deal with
        if (stockPtr->hasEarnings) {
            continue;
        }

        // clear to make all the update!
        stockPtr->announcementDate = date;
        stockPtr->periodEnding = period_ending;
        stockPtr->estimatedEPS = strtod(estimate.c_str(),     NULL);
        stockPtr->reportedEPS = strtod(reported.c_str(),     NULL);
        stockPtr->surprise = strtod(surprise.c_str(),     NULL);
        stockPtr->surprisePct = strtod(surprise_pct.c_str(), NULL);
        stockPtr->hasEarnings = true;

        // put in the sector's stock list
        sector_map[stockPtr->sector].stocks.push_back(stockPtr);
        ++loaded;

        // update the stock data fetch range
        if (date.empty()) continue;
        if (date < earliest_event_date) earliest_event_date=date;
        if (date > latest_event_date) latest_event_date=date;
    }

    cout << "Step2: Loaded earnings for " << loaded << " stocks ("
         << unknownSector << " missing from ETF -> 'Unknown')\n";
}

void Step3_GroupBySectorNeutral() {

    // Sector-neutral grouping:
    // - Within each sector, sort stocks by earnings surprise descending
    // - Drop the top 2 % AND bottom 2 % as outliers.
    // - Split the retained stocks evenly into Beat / Meet / Miss.
    // Note: Any leftover from the integer division is absorbed into Meet

    for (auto& kv : sector_map) {
        Sector& s = kv.second;
        if (s.stocks.empty()) {
            s.total = 0;
            s.retained  = 0;
            s.excluded  = 0;
            s.beatCount = s.meetCount = s.missCount = 0;
            continue;
        }

        // Sort descending by surprise so high-surprise stocks land at the
        // front, low-surprise (most negative) at the back.
        sort(s.stocks.begin(), s.stocks.end(),
                  [](const Stock* a, const Stock* b) {
                      return a->surprise > b->surprise;
                  });

        const int n      = static_cast<int>(s.stocks.size());
        const int cutoff = n / 50; //floor(n * 2%)
        const int retained = n - 2 * cutoff;

        s.total     = n;
        s.excluded  = 2 * cutoff;
        s.retained  = retained;
        s.beatCount = s.meetCount = s.missCount = 0;

        // Mark outliers.
        for (int i = 0; i < cutoff; ++i)
            s.stocks[i]->group = Group::OUTLIER_HIGH;
        for (int i = n - cutoff; i < n; ++i)
            s.stocks[i]->group = Group::OUTLIER_LOW;

        if (retained <= 0) continue;

        const int third   = retained / 3;
        const int beatEnd = cutoff + third; // [cutoff,  beatEnd) = Beat
        const int meetEnd = cutoff + (retained - third); // [beatEnd, meetEnd) = Meet

        for (int i = cutoff; i < beatEnd; ++i) {
            s.stocks[i]->group = Group::Beat;
            ++s.beatCount;
        }
        for (int i = beatEnd; i < meetEnd; ++i) {
            s.stocks[i]->group = Group::Meet;
            ++s.meetCount;
        }
        // Rest, other than the outliers are the Miss
        for (int i = meetEnd; i < n - cutoff; ++i) {
            s.stocks[i]->group = Group::Miss;
            ++s.missCount;
        }
    }

    cout << "Step3: Completed sector-neutral grouping into Beat / Meet / Miss.\n";
}

void Step4_PopulateGroupMaps() {
    // Walk stock_list and route every classified stock into the matching
    // group map. R2 says these maps must be keyed by stock symbol.
    beatGroup.clear();
    meetGroup.clear();
    missGroup.clear();

    for (auto& kv : stock_list) {
        Stock* s = kv.second;
        if (!s) continue;
        switch (s->group) {
            case Group::Beat: beatGroup[s->symbol] = s; break;
            case Group::Meet: meetGroup[s->symbol] = s; break;
            case Group::Miss: missGroup[s->symbol] = s; break;
            default: /* OUTLIER_HIGH / OUTLIER_LOW / UNCLASSIFIED */ break;
        }
    }

    cout << "Step4: Beat=" << beatGroup.size()
            << "  Meet=" << meetGroup.size()
            << "  Miss=" << missGroup.size() << " stocks.\n";
}
