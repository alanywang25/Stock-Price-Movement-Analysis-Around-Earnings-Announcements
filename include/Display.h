#pragma once
#include <string>
#include <map>
#include <unordered_map>
#include "Stock.h"
#include "ResultMatrix.h"

// Forward declarations for global data structures
extern std::unordered_map<std::string, fre::Stock*> stock_list;
extern std::map<std::string, fre::Sector> sector_map;
extern int N_window;

// Display functions
void DisplayStockInfo(const std::string& symbol);
void DisplayGroupInfo(const std::string& groupStr);
void DisplaySectorSummary();
void DisplayStocksBySector(const std::string& sector);
