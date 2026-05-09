#ifndef EOD_MARKET_DATA_H
#define EOD_MARKET_DATA_H

#include <string>
#include <vector>
#include <set>
#include "curl/curl.h"
#include <unordered_map>
// include <map> directly, transitive include is fragile across include-order changes
#include <map>
#include "Stock.h"

struct MemoryStruct {
    char* memory;
    size_t size;

    MemoryStruct() : memory(NULL), size(0) {}
};

void* myrealloc(void* ptr, size_t newSize);

class EODMarketData {
private:
    std::vector<std::string> symbol_list_;

    // Get the data
    std::unordered_map<std::string, fre::Stock*>& stock_list_;
    std::map<std::string, double>& iwvAdjustedClose_;

    // Hold Bootstrap_Set and Bootstrap_List by reference so
    // replacements made in fetch_bootstrap_list() actually propagate to the
    // structure that Bootstrap() consumes. Bootstrap_Set without _List is not enough
    std::set<fre::Stock*>& Bootstrap_Set;
    std::map<std::string, std::vector<std::vector<fre::Stock*>>>& Bootstrap_List;

    std::string api_token_file_;
    std::string result_file_;
    std::string url_common_;
    std::string start_date_;
    std::string end_date_;
    std::string api_token_;
    CURL* handle;

    void load_symbols();
    std::string build_request_url(const std::string& symbol) const;
    void set_common_curl_options(const std::string& requestUrl);
    void fetch_data_to_memory(const std::string& symbol);
    void parse_data(const std::string& symbol, const char* rawData);
    void trim_to_121_day_window(fre::Stock* stock);

public:
    EODMarketData(std::unordered_map<std::string, fre::Stock*>& stock_list,
                  std::set<fre::Stock*>& Bootstrap_Set_,
                  std::map<std::string, std::vector<std::vector<fre::Stock*>>>& Bootstrap_List_,
                  std::map<std::string, double>& iwvAdjustedClose,
                  const std::string& apiTokenFile,
                  const std::string& resultFile,
                  const std::string& startDate,
                  const std::string& endDate);

    ~EODMarketData();

    void fetch_bootstrap_list();
    void run_in_background();
};

#endif
