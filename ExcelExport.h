#pragma once
// Saves the election data as .csv sheets that open in Excel.
//   VoteLog.csv         one row per vote (who voted, receipt, time, seal) - NOT the candidate
//   ElectionResults.csv candidate votes, percentages and the winner

#include "BackendBridge.h"

namespace ExcelExport {
    extern const wchar_t* VOTE_LOG_FILE;
    extern const wchar_t* RESULTS_FILE;

    // Both return false when the file cannot be written (for example while it is open in Excel).
    bool AddVote(const Backend::VoteResult& vote);
    bool SaveResults(const Backend::Results& results);
}
