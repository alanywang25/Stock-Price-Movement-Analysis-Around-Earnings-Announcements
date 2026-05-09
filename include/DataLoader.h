#pragma once
#include <string>
#include "Stock.h"

// Data loading functions
void Step1_LoadETFHoldings(const std::string& etfCsvPath);
void Step2_LoadEarningsAnnouncements(const std::string& earningsCsvPath);
void Step3_GroupBySectorNeutral();
void Step4_PopulateGroupMaps();
