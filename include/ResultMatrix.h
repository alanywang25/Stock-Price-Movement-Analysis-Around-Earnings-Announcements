#pragma once
#include <vector>
#include <string>

//   result_matrix[group_idx][stat_idx][day_idx]
//
//   group_idx :  index into the global Group_name vector
//                (0 = Beat, 1 = Meet, 2 = Miss)
//   stat_idx  :  one of the fre::ResultStat enum values below
//   day_idx   :  0 .. 2*N_window  (event day t = day_idx - N_window)

extern std::vector<std::string> Group_name;
extern std::vector<std::vector<std::vector<double>>> result_matrix;

namespace fre {

enum ResultStat {
    STAT_E_AAR        = 0,
    STAT_AAR_STD      = 1,
    STAT_E_CAAR       = 2,
    STAT_CAAR_STD     = 3,
    STAT_T_STAT       = 4,
    STAT_CI_LOW_AAR   = 5,
    STAT_CI_HIGH_AAR  = 6,
    STAT_CI_LOW_CAAR  = 7,
    STAT_CI_HIGH_CAAR = 8,
    STAT_COUNT        = 9
};

// Translate a group label ("Beat" / "Meet" / "Miss") to its index in
// Group_name.  Returns -1 when the label is unknown.
inline int group_index_of(const std::string& gname) {
    for (int i = 0; i < static_cast<int>(::Group_name.size()); ++i) {
        if (::Group_name[i] == gname) return i;
    }
    return -1;
}

// True iff result_matrix has been populated for group g (i.e. the bootstrap
// has produced a non-empty E_AAR row for that group).
inline bool result_ready_for(int g) {
    if (g < 0) return false;
    if (static_cast<int>(::result_matrix.size()) <= g) return false;
    if (static_cast<int>(::result_matrix[g].size()) <= STAT_E_AAR) return false;
    if (::result_matrix[g][STAT_E_AAR].empty()) return false;
    return true;
}

// True iff every group has bootstrap statistics ready.
inline bool result_ready_for_all() {
    if (::Group_name.empty()) return false;
    for (int i = 0; i < static_cast<int>(::Group_name.size()); ++i) {
        if (!result_ready_for(i)) return false;
    }
    return true;
}

} // namespace fre
