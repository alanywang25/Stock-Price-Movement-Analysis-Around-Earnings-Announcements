#include <iostream>
#include <vector>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include "include/Stock.h"
#include "include/LinearAlgebra.h"
#include "include/Bootstrapping.h"
#include "include/ResultMatrix.h"

using namespace std;
using namespace fre;

// Forward declarations for global variables
extern unordered_map<string, Stock*> stock_list;
extern map<string, Stock*> beatGroup;
extern map<string, Stock*> meetGroup;
extern map<string, Stock*> missGroup;
extern vector<map<string, Stock*>*> Group_list;
// Group_name and result_matrix are declared in ResultMatrix.h
extern map<string, vector<vector<Stock*>>> Bootstrap_List;
extern set<Stock*> Bootstrap_Set;
extern map<string, double> iwvAdjustedClose;
extern int N_window;

void populate_bootstrap_list_set() {
    Bootstrap_List.clear();
    Bootstrap_Set.clear();

    for (int g = 0; g < static_cast<int>(Group_list.size()); g++) {

        vector<Stock*> pool;
        for (auto itr = Group_list[g]->begin(); itr != Group_list[g]->end(); ++itr) {
            Stock* s = itr->second;
            if (s == nullptr) continue;
            pool.push_back(s);
        }

        if (pool.size() < 30) {
            cerr << "[populate_bootstrap_list_set] Group "
                 << Group_name[g] << " has fewer than 30 stocks. Skipped.\n";
            continue;
        }

        Bootstrap_List[Group_name[g]] = vector<vector<Stock*>>();

        for (int b = 0; b < 40; b++) {
            vector<Stock*> stock_30_;
            vector<Stock*> roundPool = pool;   // local copy for this round

            for (int j = 0; j < 30; j++) {
                int idx = rand() % static_cast<int>(roundPool.size());
                stock_30_.push_back(roundPool[idx]);
                Bootstrap_Set.insert(roundPool[idx]);
                
                std::swap(roundPool[idx], roundPool.back());
                roundPool.pop_back();   // remove selected stock 
            }

            Bootstrap_List[Group_name[g]].push_back(stock_30_);
        }
    }
}

void ComputeReturns()
{
    // Goal:
    //   For every stock compute:
    //     1) dailyReturns       R_it  = log(P_t / P_{t-1})
    //     2) cumulativeReturns  cumsum(dailyReturns)
    //     3) iwvDailyReturns    R_mt  = log(IWV_t / IWV_{t-1}), looked up
    //                           in the global iwvAdjustedClose on the
    //                           SAME dates as the stock's window.

    if (iwvAdjustedClose.empty()) {
        cerr << "[ComputeReturns] iwvAdjustedClose is empty; "
             << "run option 1 to fetch market data first.\n";
        return;
    }

    size_t computed = 0;
    size_t skipped  = 0;

    for (auto& kv : stock_list) {
        Stock* s = kv.second;
        if (s == nullptr) continue;

        // Reset all three vectors so the function is safely re-runnable
        // (e.g. if the user picks option 1 again with a different N).
        s->dailyReturns.clear();
        s->cumulativeReturns.clear();
        s->iwvDailyReturns.clear();
        s->AR.clear();

        const auto& window = s->adjustedClose_windowed;   // sorted ascending by date
        if (window.size() < 2) {
            continue;
        }

        const size_t expected = window.size() - 1;
        s->dailyReturns.reserve(expected);
        s->cumulativeReturns.reserve(expected);
        s->iwvDailyReturns.reserve(expected);

        // First date sets the "previous" cursor for both series.
        auto winIt       = window.begin();
        auto prevStockIt = winIt;                              // P_{t-1} side
        auto prevIwvIt   = iwvAdjustedClose.find(winIt->first);
        if (prevIwvIt == iwvAdjustedClose.end()) {
            // IWV has no quote on this stock's window-start date.
            ++skipped;
            continue;
        }

        bool   ok  = true;
        double cum = 0.0;

        for (++winIt; winIt != window.end(); ++winIt) {
            // ---- Stock log return on (prev, curr) ---------------------
            if (prevStockIt->second <= 0.0) {
                // Non-positive prior price would explode the log.
                ok = false;
                break;
            }
            const double stockRet =
                log(winIt->second / prevStockIt->second);
            s->dailyReturns.push_back(stockRet);

            cum += stockRet;
            s->cumulativeReturns.push_back(cum);

            // ---- IWV log return on the same two dates ----------------
            auto currIwvIt = iwvAdjustedClose.find(winIt->first);
            if (currIwvIt == iwvAdjustedClose.end() ||
                prevIwvIt->second <= 0.0) {
                ok = false;
                break;
            }
            s->iwvDailyReturns.push_back(
                log(currIwvIt->second / prevIwvIt->second));

            // Advance both cursors for the next iteration.
            prevStockIt = winIt;
            prevIwvIt   = currIwvIt;
        }

        if (!ok || s->dailyReturns.empty() ||
            s->dailyReturns.size() != s->iwvDailyReturns.size()) {
            // Partial series silently biases AAR/CAAR -- nuke all three.
            s->dailyReturns.clear();
            s->cumulativeReturns.clear();
            s->iwvDailyReturns.clear();
            s->AR.clear();
            ++skipped;
        } else {
            ++computed;
        }
    }

    cout << "[ComputeReturns] computed daily / cumulative / IWV returns for "
         << computed << " stock(s); skipped " << skipped
         << " (missing benchmark or window data).\n";
}

void ComputeAR(){
    for (auto itr = stock_list.begin();itr!=stock_list.end();itr++){
        itr->second->compute_AR();
    }
}

void Bootstrap(){

    const int T = 2 * N_window + 1;

    // (Re)allocate the global result_matrix to hold every group's seven
    // statistic vectors.  All inner vectors start empty; only groups that
    // actually have bootstrap data fill them in below.  Re-running Bootstrap
    // (e.g. after the user picks a different N) therefore wipes any stale
    // numbers from the previous run.
    result_matrix.assign(
        Group_name.size(),
        vector<vector<double>>(static_cast<size_t>(STAT_COUNT)));

    // go through Beat / Meet / Miss
    for (int g = 0; g < static_cast<int>(Group_list.size()); g++){

        string group_name = Group_name[g];

        if (Bootstrap_List.find(group_name) == Bootstrap_List.end() ||
            Bootstrap_List[group_name].empty()) {
            cerr << "[Bootstrap] No bootstrap samples for group "
                 << group_name << ". Skipped.\n";
            continue;
        }

        const int B = static_cast<int>(Bootstrap_List[group_name].size());

        Vector sumAAR(T, 0.0);
        Vector sumCAAR(T, 0.0);
        Vector sumSqAAR(T, 0.0);
        Vector sumSqCAAR(T, 0.0);

        int validRounds = 0;

        // one bootstrap round gives one AAR(t) path and one CAAR(t) path
        for (int k = 0; k < B; k++){

            Vector roundAAR(T, 0.0);
            Vector roundCAAR(T, 0.0);
            int validStocks = 0;

            // average 30 sampled stocks into this round's AAR(t)
            for (int j = 0; j < static_cast<int>(Bootstrap_List[group_name][k].size()); j++){
                Stock* s = Bootstrap_List[group_name][k][j];
                if (s == nullptr) continue;
                if (static_cast<int>(s->AR.size()) != T) continue;

                roundAAR += s->AR;
                validStocks++;
            }

            if (validStocks == 0) continue;

            roundAAR = roundAAR / static_cast<double>(validStocks);
            roundCAAR = cumsum(roundAAR);

            // accumulate across bootstrap rounds
            sumAAR += roundAAR;
            sumCAAR += roundCAAR;
            sumSqAAR += square(roundAAR);
            sumSqCAAR += square(roundCAAR);

            validRounds++;
        }

        if (validRounds < 2) {
            cerr << "[Bootstrap] Not enough valid bootstrap rounds for group "
                 << group_name << ". Skipped.\n";
            continue;
        }

        // Means.
        Vector eAAR  = sumAAR  / static_cast<double>(validRounds);
        Vector eCAAR = sumCAAR / static_cast<double>(validRounds);

        // Standard deviations across the B bootstrap rounds.
        Vector aarStd(T, 0.0);
        Vector caarStd(T, 0.0);
        for (int x = 0; x < T; x++){
            double aarVariance =
                (sumSqAAR[x] - validRounds * eAAR[x] * eAAR[x])
                / static_cast<double>(validRounds - 1);

            double caarVariance =
                (sumSqCAAR[x] - validRounds * eCAAR[x] * eCAAR[x])
                / static_cast<double>(validRounds - 1);

            if (aarVariance  < 0.0) aarVariance  = 0.0;
            if (caarVariance < 0.0) caarVariance = 0.0;

            aarStd[x]  = sqrt(aarVariance);
            caarStd[x] = sqrt(caarVariance);
        }

        // Publish to result_matrix.  t_stat / CI rows stay empty until
        // compute_t_stat() runs.
        result_matrix[g][STAT_E_AAR]    = std::move(eAAR);
        result_matrix[g][STAT_AAR_STD]  = std::move(aarStd);
        result_matrix[g][STAT_E_CAAR]   = std::move(eCAAR);
        result_matrix[g][STAT_CAAR_STD] = std::move(caarStd);
    }
}

void compute_t_stat(){
    int T = 2 * N_window + 1;

    for (int i = 0; i < static_cast<int>(Group_list.size()); i++){
        if (!result_ready_for(i)) continue;

        const Vector& meanVec     = result_matrix[i][STAT_E_AAR];
        const Vector& stdVec      = result_matrix[i][STAT_AAR_STD];
        const Vector& meanCaarVec = result_matrix[i][STAT_E_CAAR];
        const Vector& stdCaarVec  = result_matrix[i][STAT_CAAR_STD];

        if (meanVec.size()     != static_cast<size_t>(T) ||
            stdVec.size()      != static_cast<size_t>(T) ||
            meanCaarVec.size() != static_cast<size_t>(T) ||
            stdCaarVec.size()  != static_cast<size_t>(T)) {
            continue;
        }

        Vector t_stat_tmp(T, 0.0);
        for (int j = 0; j < T; j++){
            t_stat_tmp[j] = (stdVec[j] != 0.0) ? meanVec[j] / stdVec[j] : 0.0;
        }

        result_matrix[i][STAT_T_STAT]       = std::move(t_stat_tmp);
        result_matrix[i][STAT_CI_LOW_AAR]   = meanVec     - 1.96 * stdVec;
        result_matrix[i][STAT_CI_HIGH_AAR]  = meanVec     + 1.96 * stdVec;
        result_matrix[i][STAT_CI_LOW_CAAR]  = meanCaarVec - 1.96 * stdCaarVec;
        result_matrix[i][STAT_CI_HIGH_CAAR] = meanCaarVec + 1.96 * stdCaarVec;
    }
}
