#pragma once
// Connects the window to the backend (03_Source_Code/ElectronicVoting.cpp).
// Every check, vote, seal, receipt and file write is done by the backend's own functions.

#include <string>
#include <vector>

namespace Backend {

    struct Ballot {
        bool open = false;                 // true when this voter may vote now
        std::string message;               // what the backend printed before the ballot
        std::vector<std::string> names;    // candidates in this ballot's random order
    };

    struct VoteResult {
        bool counted = false;
        std::string message;               // backend message when the vote was not counted
        std::string receipt;               // the VOTE RECEIPT block printed by the backend
        std::string code;                  // receipt code
        std::string voter;                 // "Name (ID 1001)"
        int ballotNo = 0;                  // position of this ballot in votes.txt
        std::string voterId;
        std::string voterName;
        std::string time;
        std::string seal;
        std::string status;
    };

    struct Row {
        std::vector<std::string> cells;
    };

    struct BoxCheck {
        bool safe = true;
        std::vector<Row> rows;             // "Ballots in box", "Damaged ballots", ...
        std::string result;                // RESULT line(s)
        std::string output;                // full backend output
    };

    struct Results {
        std::vector<Row> rows;             // candidate, votes, percent, bar
        std::string headline;              // WINNER / TIE / no valid votes
        std::string summary;               // lines printed under the bar chart
        std::string output;                // full backend output
        std::string createdAt;             // time the results were shown
    };

    void Start();                                                    // same start-up as main()
    bool ElectionOpen();
    Ballot ShowBallot(const std::string& voterId);                   // STEP 1 (ballot)
    VoteResult CastVote(const std::string& voterId, int choice);     // STEP 1 (vote)
    std::string VerifyReceipt(const std::string& voterId, const std::string& code); // STEP 2
    BoxCheck BallotBoxCheck();                                       // STEP 3
    std::string TamperReport();                                      // STEP 3 (admin)
    bool IsAdminPin(const std::string& pin);
    Results CloseElectionAndShowResults();                           // STEP 4 (admin)
}
