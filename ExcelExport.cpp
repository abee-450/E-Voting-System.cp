#include "ExcelExport.h"
#include "TextUtil.h"

#include <fstream>
#include <string>
#include <vector>

namespace {

    const char* VOTE_LOG = "VoteLog.csv";
    const char* RESULTS = "ElectionResults.csv";

    // One CSV cell: wrapped in quotes when it contains a comma, quote or line break.
    std::string Cell(const std::string& value) {
        if (value.find_first_of(",\"\r\n") == std::string::npos)
            return value;
        std::string quoted = "\"";
        for (char c : value) {
            if (c == '"')
                quoted += '"';
            quoted += c;
        }
        return quoted + "\"";
    }

    void WriteRow(std::ofstream& file, const std::vector<std::string>& cells) {
        for (size_t i = 0; i < cells.size(); i++)
            file << (i > 0 ? "," : "") << Cell(cells[i]);
        file << "\n";
    }

    bool FileExists(const char* name) {
        std::ifstream file(name);
        return (bool)file;
    }
}

namespace ExcelExport {

    const wchar_t* VOTE_LOG_FILE = L"VoteLog.csv";
    const wchar_t* RESULTS_FILE = L"ElectionResults.csv";

    bool AddVote(const Backend::VoteResult& vote) {
        bool isNew = !FileExists(VOTE_LOG);
        std::ofstream file(VOTE_LOG, std::ios::app);
        if (!file)
            return false;
        if (isNew)
            WriteRow(file, { "Ballot No", "Voter ID", "Voter Name", "Receipt Code", "Time", "Seal", "Status" });
        WriteRow(file, { std::to_string(vote.ballotNo), vote.voterId, vote.voterName, vote.code,
                         vote.time, vote.seal, vote.status });
        return (bool)file;
    }

    bool SaveResults(const Backend::Results& results) {
        std::ofstream file(RESULTS);
        if (!file)
            return false;

        WriteRow(file, { "ELECTION RESULTS" });
        WriteRow(file, { "Results created at", results.createdAt });
        WriteRow(file, {});
        WriteRow(file, { "Candidate", "Votes", "Percentage" });
        for (const Backend::Row& row : results.rows)
            WriteRow(file, { row.cells[0], row.cells[1], row.cells[2] });
        WriteRow(file, {});

        // Lines printed by showResults() under the bar chart, e.g. "Valid votes counted: 3 out of 8 ..."
        for (const std::string& line : Text::Lines(results.summary)) {
            if (Text::StartsWith(line, "WINNER") || Text::StartsWith(line, "Result: TIE") ||
                Text::StartsWith(line, "- ") || Text::StartsWith(line, "No valid votes"))
                continue;
            size_t colon = line.find(':');
            if (colon == std::string::npos)
                WriteRow(file, { line });
            else
                WriteRow(file, { Text::Trim(line.substr(0, colon)), Text::Trim(line.substr(colon + 1)) });
        }
        WriteRow(file, { "Result", results.headline });
        return (bool)file;
    }
}
