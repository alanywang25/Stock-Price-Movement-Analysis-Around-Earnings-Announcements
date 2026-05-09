#include <iostream>
#include <iomanip>
#include <vector>
#include <map>
#include <string>
#include <cmath>
#include <limits>
#include <unordered_map>
#include <array>
#include <memory>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <set>
#include <thread>

#include <curl/curl.h>
#include "include/Stock.h"
#include "include/Group.h"
#include "include/LinearAlgebra.h"
#include "include/Gnuplot.h"
#include "include/EODMarketData.h"
#include "include/Display.h"
#include "include/Export.h"
#include "include/Visualization.h"
#include "include/Bootstrapping.h"
#include "include/DataLoader.h"
#include "include/Utils.h"

using namespace std;
using namespace fre;

// ============================================================================
// Global Data Structures
// ============================================================================
unordered_map<string, Stock*> stock_list;
map<string, Sector> sector_map;

map<string, vector<vector<Stock*>>> Bootstrap_List;
set<Stock*> Bootstrap_Set;

map<string, Stock*> beatGroup;
map<string, Stock*> meetGroup;
map<string, Stock*> missGroup;

vector<map<string, Stock*>*> Group_list {&beatGroup, &meetGroup, &missGroup};
vector<string> Group_name {"Beat", "Meet", "Miss"};

string earliest_event_date = "2050-12-31";
string latest_event_date = "2000-01-01";

map<string, double> iwvAdjustedClose;

int N_window = 30;

// ----------------------------------------------------------------------------
// Single 3-D bootstrap result store.
//   result_matrix[group_idx][stat_idx][day_idx]
// replaces the seven removed maps (E_AAR, AAR_STD, E_CAAR, CAAR_STD,
// t_stat, CI_Low, CI_High).  See include/ResultMatrix.h for the layout.
// ----------------------------------------------------------------------------
vector<vector<vector<double>>> result_matrix;

// ============================================================================
// Main Function
// ============================================================================
int main()
{
    srand((unsigned)time(NULL));

    Step1_LoadETFHoldings("data/iShares-Russell-3000-ETF_fund.csv");
    Step2_LoadEarningsAnnouncements("data/Russell3000EarningsAnnouncements.csv");
    Step3_GroupBySectorNeutral();
    Step4_PopulateGroupMaps();
    populate_bootstrap_list_set();

    bool marketDataReady = false;

    EODMarketData* eodMarketData = nullptr;
    try
    {
        eodMarketData = new EODMarketData(stock_list,
                                          Bootstrap_Set,
                                          Bootstrap_List,
                                          iwvAdjustedClose,
                                          "include/api_token.txt",
                                          "Results.txt",
                                          earliest_event_date,
                                          latest_event_date);

        eodMarketData->fetch_bootstrap_list();
        marketDataReady = !iwvAdjustedClose.empty();
    }
    catch (const exception& ex) {
        cerr << "Exception while fetching market data: " << ex.what() << endl;
        cerr << "Continuing -- options that need price data will be unavailable.\n";
    }
    catch (...) {
        cerr << "Unknown exception while fetching market data.\n";
        cerr << "Continuing -- options that need price data will be unavailable.\n";
    }
    std::thread t(&EODMarketData::run_in_background, eodMarketData);

    // ---- Menu loop ----------------------------------------------------------
    int choice = 0;
    while (true)
    {
        cout << "\n========= Earnings Impact Analysis Menu =========\n";
        cout << " 1. Enter N (30..60) to slice 2N+2 prices (=> 2N+1 daily returns)\n";
        cout << " 2. Pull information for one stock\n";
        cout << " 3. Show Bootstrap[ 30 stocks | 40 times ] Test Statistics for one group\n";
        cout << " 4. Display gnuplot chart of E[CAAR(t)] for all three groups (X11)\n";
        cout << " 5. Display gnuplot chart of E[AAR(t)] for all three groups (X11)\n";
        cout << " 6. Display gnuplot chart of AAR_STD(t) for all three groups (X11)\n";
        cout << " 7. Display gnuplot chart of CAAR_STD(t) for all three groups (X11)\n";
        cout << " 8. Display gnuplot chart of AR/Returns for one stock (X11)\n";
        cout << " 9. Export bootstrap results to CSV (Beat/Meet/Miss)\n";
        cout << "10. Export individual stock data to CSV\n";
        cout << "11. Show all stocks in a sector\n";
        cout << "12. Show sector summary report\n";
        cout << "13. Exit\n";
        cout << "Enter your choice: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input -- please enter an integer 1..13.\n";
            continue;
        }

        switch (choice)
        {
            case 1: {
                if (!marketDataReady) {
                    cout << "Market data was not fetched at startup -- "
                         << "fix the API token / network and rerun.\n";
                    break;
                }
                if (!ReadAndValidateN(N_window)) {
                    cout << "Failed to read a valid N (must satisfy 30 <= N <= 60).\n";
                    break;
                }

                change_N();
                ComputeReturns();
                ComputeAR();
                Bootstrap();
                compute_t_stat();
                cout << "\nBootstrap analysis complete with 40 iterations, 30 stocks per sample.\n";
                cout << "Statistics are now ready. Use menu option 3 to view results by group.\n";
                break;
            }

            case 2: {
                string symbol;
                cout << "Enter stock symbol: ";
                cin  >> symbol;
                symbol = toUpper(symbol);
                DisplayStockInfo(symbol);
                break;
            }

            case 3: {
                string groupStr;
                cout << "Choose group [Beat / Meet / Miss]: ";
                cin  >> groupStr;
                DisplayGroupInfo(groupStr);
                break;
            }

            case 4: {
                PlotCAARWithGnuplot();
                break;
            }

            case 5: {
                PlotAARWithGnuplot();
                break;
            }

            case 6: {
                PlotAARSTDWithGnuplot();
                break;
            }

            case 7: {
                PlotCAARSTDWithGnuplot();
                break;
            }

            case 8: {
                string symbol;
                cout << "Enter stock symbol: ";
                cin  >> symbol;
                symbol = toUpper(symbol);
                PlotStockARWithGnuplot(symbol);
                break;
            }

            case 9: {
                ExportBootstrapToCSV();
                break;
            }

            case 10: {
                string symbol;
                cout << "Enter stock symbol: ";
                cin  >> symbol;
                symbol = toUpper(symbol);
                ExportStockToCSV(symbol);
                break;
            }

            case 11: {
                cout << "Available sectors:\n";
                for (const auto& kv : sector_map)
                    cout << "  " << kv.first << "\n";
                string sector;
                cout << "Enter sector name: ";
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                getline(cin, sector);
                DisplayStocksBySector(sector);
                break;
            }

            case 12: {
                DisplaySectorSummary();
                break;
            }

            case 13: {
                cout << "Exiting program. Goodbye.\n";
                return 0;
            }

            default:
                cout << "Invalid choice -- please pick a number from 1 to 13.\n" << endl;
                break;
        }
    }
    t.join();
    delete eodMarketData;
    eodMarketData = nullptr;
    return 0;
}
