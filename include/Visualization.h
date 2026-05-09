#pragma once
#include <vector>
#include <string>
#include <map>
#include "LinearAlgebra.h"
#include "Stock.h"

// Visualization functions for gnuplot
fre::Vector BuildCAARFromGroup(const std::map<std::string, fre::Stock*>& groupMap);
bool PlotCAARWithGnuplot();
bool PlotAARWithGnuplot();
bool PlotAARSTDWithGnuplot();
bool PlotCAARSTDWithGnuplot();
bool PlotStockARWithGnuplot(const std::string& symbol);
