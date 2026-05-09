#pragma once
#include <vector>
#include <string>
#include <map>
#include "Stock.h"

// Analysis and bootstrap functions
void populate_bootstrap_list_set();
void ComputeReturns();
void ComputeAR();
void Bootstrap();
void compute_t_stat();
