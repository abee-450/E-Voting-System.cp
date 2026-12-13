// The backend file 03_Source_Code/ElectronicVoting.cpp is compiled here exactly as it is
// (it is NOT copied or edited). The window calls the backend's own functions:
// castVote(), verifyReceipt(), auditBox(), tamperReport(), showResults(), ...
// The backend reads from cin and writes to cout, so for each call cin is filled with the
// answers typed in the window and cout is collected and shown in the window.

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cstdio>

// A window has no console screen, so the backend's clearScreen() (system("cls")) has nothing to clear.
#define system(command) ((void)(command))
// The window starts from wWinMain, so the console program's main() gets another name here.
#define main ConsoleProgramMain
#include "../../03_Source_Code/ElectronicVoting.cpp"
#undef main
#undef system

#include "BackendBridge.h"
#include "TextUtil.h"

namespace {

    // Same Admin PIN that main() in ElectronicVoting.cpp checks.
    const int ADMIN_PIN = 1234;

    // Seed used for the ballot that is on screen, so castVote() builds the same random order.
    unsigned int ballotSeed = 0;

    // Runs one backend function with cin = 'input' and returns everything it wrote to cout.
    template <typename Function>
    std::string RunBackend(const std::string& input, Function function) {
        std::istringstream in(input);
        std::ostringstream out;
        std::streambuf* oldIn = std::cin.rdbuf(in.rdbuf());
        std::streambuf* oldOut = std::cout.rdbuf(out.rdbuf());
        std::cin.clear();
        function();
        std::cout.flush();
        std::cin.rdbuf(oldIn);
        std::cout.rdbuf(oldOut);
        std::cin.clear();
        return out.str();
    }

    // Text castVote() printed after its "STEP 1" heading and the "Enter your Voter ID: " prompt.
    std::string CastVoteBody(const std::string& output) {
        std::string body = Text::After(output, "STEP 1: CAST YOUR VOTE ==========\n");
        const std::string prompt = "Enter your Voter ID: ";
        if (Text::StartsWith(body, prompt))
            body = body.substr(prompt.size());
        return body;
    }

    std::string LastLine(const std::string& text) {
        std::vector<std::string> lines = Text::Lines(text);
        for (size_t i = lines.size(); i > 0; i--) {
            std::string line = Text::Trim(lines[i - 1]);
            if (!line.empty())
                return line;
        }
        return "";
    }
}

namespace Backend {

    void Start() {
        // Same as the first lines of main()
        srand((unsigned int)time(0));
        loadData();
    }

    bool ElectionOpen() {
        return electionOpen;
    }

    Ballot ShowBallot(const std::string& voterId) {
        Ballot ballot;

        ballotSeed = (unsigned int)rand() * 32768u + (unsigned int)rand();
        srand(ballotSeed);

        // castVote() checks the ID, prints the welcome text and the ballot, then asks for a choice.
        // Choice 0 is not a candidate number, so castVote() stops there and saves nothing.
        std::string body = CastVoteBody(RunBackend(voterId + "\n0\n", castVote));

        size_t ballotStart = body.find("--- BALLOT");
        if (ballotStart == std::string::npos) {
            ballot.message = Text::Trim(body);
            return ballot;
        }

        ballot.message = Text::Trim(body.substr(0, ballotStart));
        std::vector<std::string> lines = Text::Lines(body.substr(ballotStart));
        for (size_t i = 1; i < lines.size(); i++) {
            if (Text::StartsWith(lines[i], "Enter your choice"))
                break;
            size_t dot = lines[i].find(". ");
            if (dot != std::string::npos)
                ballot.names.push_back(lines[i].substr(dot + 2));
        }
        ballot.open = !ballot.names.empty();
        return ballot;
    }

    VoteResult CastVote(const std::string& voterId, int choice) {
        VoteResult result;

        // Same seed as ShowBallot(), so castVote() shows the voter the same order again.
        srand(ballotSeed);
        // Answers for castVote(): Voter ID, ballot number, confirm (1 = Yes)
        std::string input = voterId + "\n" + std::to_string(choice) + "\n1\n";
        std::string output = RunBackend(input, castVote);

        size_t receiptStart = output.find("************ VOTE RECEIPT");
        if (receiptStart == std::string::npos) {
            result.message = LastLine(CastVoteBody(output));
            return result;
        }

        result.counted = true;
        result.receipt = Text::Trim(output.substr(receiptStart));
        for (const std::string& line : Text::Lines(result.receipt)) {
            if (Text::StartsWith(line, "Receipt"))
                result.code = Text::ValueAfterColon(line);
            else if (Text::StartsWith(line, "Voter"))
                result.voter = Text::ValueAfterColon(line);
            else if (Text::StartsWith(line, "Time"))
                result.time = Text::ValueAfterColon(line);
            else if (Text::StartsWith(line, "Seal"))
                result.seal = Text::ValueAfterColon(line);
            else if (Text::StartsWith(line, "Status"))
                result.status = Text::ValueAfterColon(line);
        }
        result.voterId = voterId;
        int v = findVoter(voterId);
        if (v != -1)
            result.voterName = voters[v].name;
        result.ballotNo = scanBox();   // the new ballot is the last one in votes.txt
        return result;
    }

    std::string VerifyReceipt(const std::string& voterId, const std::string& code) {
        // Answers for verifyReceipt(): Voter ID, Receipt Code
        std::string output = RunBackend(voterId + "\n" + code + "\n", verifyReceipt);
        return Text::Trim(Text::After(output, "Enter Receipt Code: "));
    }

    BoxCheck BallotBoxCheck() {
        BoxCheck check;
        check.output = Text::Trim(RunBackend("", [&check]() { check.safe = auditBox(true); }));

        for (const std::string& line : Text::Lines(check.output)) {
            std::string text = Text::Trim(line);
            if (text.empty() || Text::StartsWith(text, "=========="))
                continue;
            if (Text::StartsWith(text, "RESULT:") || !check.result.empty()) {
                check.result += (check.result.empty() ? "" : "\n") + text;
                continue;
            }
            size_t colon = text.find(':');
            if (colon != std::string::npos) {
                Row row;
                row.cells.push_back(Text::Trim(text.substr(0, colon)));
                row.cells.push_back(Text::Trim(text.substr(colon + 1)));
                check.rows.push_back(row);
            }
        }
        return check;
    }

    std::string TamperReport() {
        return Text::Trim(RunBackend("", tamperReport));
    }

    bool IsAdminPin(const std::string& pin) {
        std::string p = Text::Trim(pin);
        return p.size() <= 9 && Text::IsDigits(p) && atoi(p.c_str()) == ADMIN_PIN;
    }

    Results CloseElectionAndShowResults() {
        Results results;

        // Same as STEP 4 in main() after a correct Admin PIN
        electionOpen = false;
        ofstream closed("closed.txt");
        closed << "closed";
        closed.close();
        results.output = Text::Trim(RunBackend("", showResults));
        results.createdAt = currentTime();

        int total = 0;
        for (int i = 0; i < TOTAL; i++)
            total += candidates[i].votes;

        if (total > 0) {
            for (int i = 0; i < TOTAL; i++) {
                Row row;
                row.cells.push_back(candidates[i].name);
                row.cells.push_back(std::to_string(candidates[i].votes));
                row.cells.push_back(std::to_string(candidates[i].votes * 100 / total) + "%");
                row.cells.push_back(std::string(candidates[i].votes, '#'));
                results.rows.push_back(row);
            }
        }

        std::string tieNames;
        bool tie = false;
        for (const std::string& line : Text::Lines(results.output)) {
            std::string text = Text::Trim(line);
            if (text.empty() || Text::StartsWith(text, "==========") || line.find("\t: ") != std::string::npos)
                continue;
            results.summary += (results.summary.empty() ? "" : "\n") + text;

            if (Text::StartsWith(text, "WINNER:") || Text::StartsWith(text, "No valid votes"))
                results.headline = text;
            else if (Text::StartsWith(text, "Result: TIE"))
                tie = true;
            else if (tie && Text::StartsWith(text, "- "))
                tieNames += (tieNames.empty() ? "" : ", ") + text.substr(2);
        }
        if (tie)
            results.headline = "TIE between: " + tieNames;
        return results;
    }
}
