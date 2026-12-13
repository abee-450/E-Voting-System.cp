// Voting logic. Same rules and file formats as the console program.
#pragma once
#include <string>
#include <vector>

const int TOTAL = 4;    // candidates
const int VOTERS = 8;   // registered voters
const int MAXB = 100;   // maximum ballots

struct Candidate {
    std::string name;
    int votes;
};

struct Voter {
    std::string id;
    std::string name;
    bool voted;
    int receipt;
};

extern Candidate candidates[TOTAL];
extern Voter voters[VOTERS];
extern bool electionOpen;

enum VoterStatus { NOT_REGISTERED, ALREADY_VOTED, MAY_VOTE_AGAIN, MAY_VOTE };
enum ReceiptStatus { RECEIPT_VALID, RECEIPT_NOT_COUNTED, RECEIPT_NOT_FOUND };

struct Receipt {
    int code;
    unsigned int seal;
    std::string time;
};

struct Audit {
    int ballots;
    int logEntries;
    int damaged;
    int missing;
    unsigned int latestSeal;
    bool safe;
};

void loadData();
int findVoter(const std::string& id);
VoterStatus checkVoter(const std::string& id);
void mixOrder(int order[]);
bool castVote(int voterIndex, int candidate, Receipt& out);
ReceiptStatus verifyReceipt(const std::string& id, int code);
Audit auditBox();
std::vector<std::string> tamperReport();   // also appends to tamper_log.txt
void closeElection();
int recount();                             // returns number of damaged ballots
