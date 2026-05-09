#pragma once
#include <string>
#include "Stock.h"

// Export functions for CSV output
void ExportBootstrapToCSV();
void ExportStockToCSV(const std::string& symbol);
