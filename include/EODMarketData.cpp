#include "EODMarketData.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>   // std::next for map iterators (event-window trim)
#include <sstream>
#include <stdexcept>
#include <vector>
#include <unordered_map>
#include "Stock.h"

using namespace std;

void* myrealloc(void* ptr, size_t newSize)
{
    if (ptr) {
        return realloc(ptr, newSize);
    }
    return malloc(newSize);
}

size_t write_data2(void* ptr, size_t dataSize, size_t nmemb, void* data)
{
    size_t realsize = dataSize * nmemb;
    MemoryStruct* mem = (MemoryStruct*)data;
    char* newMem = (char*)myrealloc(mem->memory, mem->size + realsize + 1);
    if (!newMem) {
        return 0;
    }
    mem->memory = newMem;
    memcpy(&(mem->memory[mem->size]), ptr, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;
    return realsize;
}

static string read_api_token(const string& filename)
{
    ifstream fin(filename);
    string token;
    if (fin.is_open()) {
        getline(fin, token);
        fin.close();
    }
    else {
        throw runtime_error("Failed to open API token file: " + filename);
    }
    return token;
}


// Based on the loaded stock_list, traverse and get all the loaded in to the symbol_list_ for fetch
void EODMarketData::load_symbols()
{
    std::unordered_map<std::string, fre::Stock*>::iterator it;
    symbol_list_.push_back("IWV"); // Make sure the benchmark data is obtained, too
    it = stock_list_.begin();
    for (;it!=stock_list_.end();it++){
        if (it->first == "IWV") continue;
        symbol_list_.push_back(it->first);
    }
}


string EODMarketData::build_request_url(const string& symbol) const
{
    return url_common_ + symbol + ".US?from=" + start_date_ + "&to=" + end_date_ + "&api_token=" + api_token_ + "&period=d";
}

void EODMarketData::set_common_curl_options(const string& requestUrl)
{
    curl_easy_setopt(handle, CURLOPT_URL, requestUrl.c_str());
    curl_easy_setopt(handle, CURLOPT_USERAGENT, "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:74.0) Gecko/20100101 Firefox/74.0");
    // 1L means enable certificate verification
    curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, 1L);
    // 2L means verify that the certificate's name matches the host
    curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, 2L);
}

void EODMarketData::fetch_data_to_memory(const string& symbol)
{
    MemoryStruct data;

    set_common_curl_options(build_request_url(symbol));

    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, write_data2);
    curl_easy_setopt(handle, CURLOPT_WRITEDATA, (void*)&data);
    CURLcode status = curl_easy_perform(handle);
    if (status != CURLE_OK) {
        free(data.memory);
        throw runtime_error(string("curl_easy_perform() failed: ") + curl_easy_strerror(status));
    }

    parse_data(symbol, data.memory);
    
    free(data.memory);
}

// Since we have the stock list, we can make the update right away
void EODMarketData::parse_data(const string& symbol, const char* rawData)
{
    if (!rawData) {
        return;
    }

    stringstream sData;
    sData.str(rawData);
    string line;
    string sDate, sAdj_close;
    double dAdj_close = 0;

    const bool IWV = (symbol == "IWV");

    while (getline(sData, line)) {
        if (line.empty()) {
            continue;
        }

        // Skip non-data lines (headers/errors); valid rows start with a date digit
        if (!(line[0] >= '0' && line[0] <= '9')) {
            continue;
        }

        // Format: Date,Open,High,Low,Close,Adjusted_close,Volume
        sDate = line.substr(0, line.find_first_of(','));
        line.erase(line.find_last_of(',')); // strip ",Volume"
        sAdj_close = line.substr(line.find_last_of(',') + 1);// take Adjusted_close
        dAdj_close = strtod(sAdj_close.c_str(), NULL);

        if (IWV){
            iwvAdjustedClose_[sDate] = dAdj_close;
        } else {
            auto it = stock_list_.find(symbol);
            if (it != stock_list_.end() && it->second != nullptr) {
                it->second->adjustedClose[sDate] = dAdj_close;
            }
        }

    }
}


void EODMarketData::trim_to_121_day_window(fre::Stock* stock)
{
    if (stock == nullptr) return;

    auto& prices = stock->adjustedClose;
    if (prices.empty()) return;

    const std::string& evt = stock->announcementDate;
    if (evt.empty()) {
        // Stock came from the ETF holdings only and never got an earnings
        // record -- no anchor to define a window around
        prices.clear();
        return;
    }

    // Day-0: first trading day with date >= announcement date
    auto day0 = prices.lower_bound(evt);
    if (day0 == prices.end()) {
        prices.clear();
        return;
    }

    // Walk N steps backwards from day-0 to find the window's first day
    auto winStart = day0;
    for (int i = 0; i < 60+1; ++i) {
        if (winStart == prices.begin()) {
            prices.clear();
            return;
        }
        --winStart;
    }

    // Walk N+1 steps forward from day-0 to find the window's last day
    auto winEnd = day0;
    for (int i = 0; i < 60; ++i) {
        auto nxt = std::next(winEnd);
        if (nxt == prices.end()) {
            prices.clear();
            return;
        }
        winEnd = nxt;
    }

    // Erase everything outside [winStart, winEnd] (winEnd is inclusive)
    prices.erase(prices.begin(), winStart);
    prices.erase(std::next(winEnd), prices.end());
    // Post-condition: prices.size() == 2 * N_ + 2.
}


string addDays(const string& dateStr, int days) {
    std::tm tm = {};
    std::istringstream ss(dateStr);
    ss >> std::get_time(&tm, "%Y-%m-%d");
    if (ss.fail()) {
        throw std::runtime_error("Invalid date format: " + dateStr);
    }

    // To prevent switching of winter summer time, add specific time the flag
    tm.tm_hour  = 12;
    tm.tm_min   = 0;
    tm.tm_sec   = 0;
    tm.tm_isdst = -1;

    // Convert time to int, which is unit in second
    std::time_t time = std::mktime(&tm);
    // Now we can safely jump time in days by the unit of second in the system of C++ time
    time += static_cast<std::time_t>(days) * 24 * 60 * 60;

    // Convert back to time format into the local time.
    std::tm* newTm = std::localtime(&time);
    
    // struct tm {
    //     int tm_year; 
    //     int tm_mon;   
    //     int tm_mday; 
    //     int tm_hour;
    //     int tm_min;
    //     int tm_sec;
    // };

    // For any tm*, we need to use the put_time to convert it back to 
    // human readable format
    std::ostringstream out;
    out << std::put_time(newTm, "%Y-%m-%d");
    return out.str();
}

EODMarketData::EODMarketData(std::unordered_map<std::string, fre::Stock*>& stock_list,
                std::set<fre::Stock*>& Bootstrap_Set_,
                std::map<std::string, std::vector<std::vector<fre::Stock*>>>& Bootstrap_List_,
                std::map<std::string, double>& iwvAdjustedClose,
                const std::string& apiTokenFile,
                const std::string& resultFile,
                const std::string& startDate,
                const std::string& endDate): stock_list_(stock_list),
                                                iwvAdjustedClose_(iwvAdjustedClose),
                                                Bootstrap_Set(Bootstrap_Set_),
                                                Bootstrap_List(Bootstrap_List_),
                                                api_token_file_(apiTokenFile),
                                                result_file_(resultFile),
                                                url_common_("https://eodhistoricaldata.com/api/eod/"),
                                                handle(NULL)
{
    load_symbols();
    api_token_ = read_api_token(api_token_file_);

    curl_global_init(CURL_GLOBAL_ALL);
    handle = curl_easy_init();
    if (!handle) {
        curl_global_cleanup();
        throw runtime_error("Curl init failed!");
    }

    // Use the max-length day range so we don't have to refetch when the
    // user changes N. We need 61 trading days strictly before the earliest
    // event and 60 strictly after the latest event (safe margin 100 calendar days for 60 trading days)
    start_date_ = addDays(startDate, -100);
    end_date_   = addDays(endDate, 100);
}

EODMarketData::~EODMarketData()
{
    if (handle) {
        curl_easy_cleanup(handle);
        handle = NULL;
    }
    curl_global_cleanup();
}

// A candidate is a valid bootstrap stock iff it is not null, not the IWV benchmark, has earnings metadata, and is not currently
// listed in Bootstrap_Set; used to build the replacement pool below
static bool is_valid_bootstrap_stock(
        fre::Stock* candidate,
        const std::set<fre::Stock*>& bootstrap_set)
{
    if (candidate == nullptr) return false;
    if (candidate->symbol == "IWV") return false;
    if (!candidate->hasEarnings) return false;
    if (bootstrap_set.find(candidate) != bootstrap_set.end()) return false;
    return true;
}

void EODMarketData::fetch_bootstrap_list(){
    size_t failures = 0;

    // Fetch the IWV benchmark. Failure let the the menu handle
    try {
        fetch_data_to_memory("IWV");
    } catch (const std::exception& ex) {
        ++failures;
        std::cerr << "WARNING: fetch failed for benchmark 'IWV': "
                  << ex.what() << "\n";
    }

    std::vector<fre::Stock*> replacement_pool;
    for (auto& kv : stock_list_) {
        if (!is_valid_bootstrap_stock(kv.second, Bootstrap_Set)) continue;
        replacement_pool.push_back(kv.second);
    }
    size_t replacement_idx = 0;

    auto rewire_bootstrap_list = [&](fre::Stock* from, fre::Stock* to) {
        for (auto& gkv : Bootstrap_List) {
            for (auto& round : gkv.second) {
                for (fre::Stock*& cell : round) {
                    if (cell == from) cell = to;
                }
            }
        }
    };

    auto try_acquire = [&](fre::Stock* s) -> bool {
        if (s == nullptr) return false;
        fetch_data_to_memory(s->symbol);                     // may throw
        if (s->adjustedClose.empty()) return false;          // bug A
        trim_to_121_day_window(s);
        if (s->adjustedClose.empty()) return false;          // bug B
        s->fetched = true;
        return true;
    };

    // Bootstrap_Set is constantly changing, so iterate over a SNAPSHOT of the initial Bootstrap_Set
    std::vector<fre::Stock*> initial_bootstrap(Bootstrap_Set.begin(), Bootstrap_Set.end());

    for (fre::Stock* original : initial_bootstrap) {
        fre::Stock* current = original;
        bool success = false;

        while (!success) {
            bool acquired = false;
            try {
                acquired = try_acquire(current);
            } catch (const std::exception& ex) {
                std::cerr << "WARNING: fetch failed for '"
                          << current->symbol << "': " << ex.what() << "\n";
            }

            // if success we go to the next stock
            if (acquired) {
                success = true;
                break;
            }
            
            // if not, we know this stock is bad one, erase it
            Bootstrap_Set.erase(current);

            fre::Stock* replacement = nullptr;
            while (replacement_idx < replacement_pool.size()) {
                fre::Stock* candidate = replacement_pool[replacement_idx++];
                if (candidate == nullptr) continue;
                // Re-check membership: a previous slot's replacement may
                // already have consumed this candidate.
                if (Bootstrap_Set.find(candidate) != Bootstrap_Set.end()) continue;
                if (candidate->fetched) continue;   // already fetched (and possibly trimmed away)
                replacement = candidate;
                break;
            }

            if (replacement == nullptr) {
                ++failures;
                std::cerr << "No replacement stock available for '"
                          << current->symbol << "'; bootstrap will be "
                          << "short by one for the original slot '"
                          << original->symbol << "'.\n";
                rewire_bootstrap_list(original, nullptr);
                break;
            }

            Bootstrap_Set.insert(replacement);
            rewire_bootstrap_list(original, replacement);
            std::cerr << "Condition Not Satisfied, Replacing  '" << current->symbol
                      << "' with '" << replacement->symbol << "'.\n";
            current = replacement;   // retry loop with the new stock
        }
    }

    if (failures > 0) {
        std::cerr << "" << failures << " bootstrap symbols failed.\n";
    }
};


void EODMarketData::run_in_background(){
    size_t failures = 0;
    for (const auto& symbol : symbol_list_) {
        if (symbol == "IWV") continue;

        auto it = stock_list_.find(symbol);
        if (it == stock_list_.end() || it->second == nullptr) continue;

        try {
            if (it->second->fetched) continue;
            fetch_data_to_memory(symbol);
            it->second->fetched = true;
        } catch (const std::exception& ex) {
            ++failures;
            std::cerr << "WARNING: fetch failed for '" << symbol
                      << "': " << ex.what() << "\n";
        }
    }
    if (failures > 0) {
        std::cerr << "" << failures << " of " << symbol_list_.size()
                  << " symbols failed to fetch.\n";
    }

    for (auto& kv:stock_list_) {
        trim_to_121_day_window(kv.second);
    }
}