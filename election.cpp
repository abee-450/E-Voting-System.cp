#include "election.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
using namespace std;

Candidate candidates[TOTAL] = { {"Ahmed Raza", 0}, {"Ayesha Malik", 0}, {"Bilal Hussain", 0}, {"Fatima Zahra", 0} };

Voter voters[VOTERS] = {
    {"1001", "Anaya Rehman", false, 0}, {"1002", "Ali Khan", false, 0},
    {"1003", "Sara Ahmed", false, 0},   {"1004", "Hamza Ali", false, 0},
    {"1005", "Fatima Noor", false, 0},  {"1006", "Usman Tariq", false, 0},
    {"1007", "Hira Aslam", false, 0},   {"1008", "Zain Abbas", false, 0}
};

bool electionOpen = true;

static int boxCand[MAXB];
static unsigned int boxTag[MAXB];
static int boxReceipt[MAXB];
static unsigned int boxSeal[MAXB];
static bool boxBad[MAXB];
static int boxWhy[MAXB];

static string currentTime() {
    time_t now = time(0);
    char text[40];
#ifdef _MSC_VER
    ctime_s(text, sizeof(text), &now);
#else
    snprintf(text, sizeof(text), "%s", ctime(&now));
#endif
    string t = text;
    return t.substr(0, t.length() - 1);
}

static unsigned int voterTag(const string& id) {
    return ((unsigned int)atoi(id.c_str()) * 7919 + 13) % 1000003;
}

static unsigned int nextSeal(unsigned int previous, int candidate, unsigned int tag, int receipt) {
    unsigned int h = (previous * 31 + candidate + 7) % 1000003;
    h = (h + tag * 17) % 1000003;
    h = (h + receipt * 13) % 1000003;
    return h;
}

int findVoter(const string& id) {
    for (int i = 0; i < VOTERS; i++)
        if (voters[i].id == id)
            return i;
    return -1;
}

static int findByTag(unsigned int tag) {
    for (int i = 0; i < VOTERS; i++)
        if (voterTag(voters[i].id) == tag)
            return i;
    return -1;
}

static string voterLabel(const string& id) {
    int v = findVoter(id);
    if (v == -1)
        return "unknown ID " + id;
    return voters[v].name + " (ID " + id + ")";
}

static int readLog(string ids[]) {
    ifstream reg("voted.txt");
    string id;
    int code;
    int count = 0;
    while (count < MAXB && reg >> id >> code) {
        ids[count] = id;
        count++;
    }
    return count;
}

static bool inLog(const string& id) {
    string ids[MAXB];
    int regs = readLog(ids);
    for (int i = 0; i < regs; i++)
        if (ids[i] == id)
            return true;
    return false;
}

static int scanBox() {
    ifstream box("votes.txt");
    int c;
    unsigned int tag;
    int receipt;
    unsigned int seal;
    unsigned int stored = 0;
    unsigned int rebuilt = 0;
    bool seen[VOTERS];
    for (int i = 0; i < VOTERS; i++)
        seen[i] = false;
    int n = 0;

    while (n < MAXB && box >> c >> tag >> receipt >> seal) {
        bool validNumber = (c >= 0 && c < TOTAL);
        bool fits = validNumber && (seal == nextSeal(stored, c, tag, receipt) || seal == nextSeal(rebuilt, c, tag, receipt));
        int v = findByTag(tag);

        boxCand[n] = c;
        boxTag[n] = tag;
        boxReceipt[n] = receipt;
        boxSeal[n] = seal;
        boxBad[n] = false;
        boxWhy[n] = 0;

        if (!fits) {
            boxBad[n] = true;
            boxWhy[n] = 1;
        }
        else if (v == -1) {
            boxBad[n] = true;
            boxWhy[n] = 3;
        }
        else if (seen[v]) {
            boxBad[n] = true;
            boxWhy[n] = 2;
        }
        else {
            seen[v] = true;
        }

        stored = seal;
        if (fits)
            rebuilt = seal;
        else
            rebuilt = nextSeal(rebuilt, validNumber ? c : 0, tag, receipt);
        n++;
    }
    return n;
}

static int findValidBallot(const string& id) {
    int n = scanBox();
    unsigned int tag = voterTag(id);
    for (int i = 0; i < n; i++)
        if (!boxBad[i] && boxTag[i] == tag)
            return i;
    return -1;
}

static bool boxHasVoter(unsigned int tag, int n) {
    for (int i = 0; i < n; i++)
        if (boxTag[i] == tag)
            return true;
    return false;
}

static int countMissing(int n, const string ids[], int regs, string names[]) {
    int missing = 0;
    for (int j = 0; j < regs; j++) {
        bool repeated = false;
        for (int k = 0; k < j; k++)
            if (ids[k] == ids[j])
                repeated = true;
        if (!repeated && !boxHasVoter(voterTag(ids[j]), n)) {
            names[missing] = voterLabel(ids[j]);
            missing++;
        }
    }
    return missing;
}

void loadData() {
    int n = scanBox();
    for (int i = 0; i < n; i++) {
        if (!boxBad[i]) {
            int v = findByTag(boxTag[i]);
            voters[v].voted = true;
            voters[v].receipt = boxReceipt[i];
        }
    }

    ifstream closed("closed.txt");
    if (closed)
        electionOpen = false;
}

VoterStatus checkVoter(const string& id) {
    if (findVoter(id) == -1)
        return NOT_REGISTERED;
    if (findValidBallot(id) != -1)
        return ALREADY_VOTED;
    if (inLog(id))
        return MAY_VOTE_AGAIN;
    return MAY_VOTE;
}

void mixOrder(int order[]) {
    for (int i = 0; i < TOTAL; i++)
        order[i] = i;
    for (int i = TOTAL - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = order[i];
        order[i] = order[j];
        order[j] = temp;
    }
}

bool castVote(int v, int picked, Receipt& out) {
    string id = voters[v].id;
    int code = 10000 + rand() % 90000;
    unsigned int tag = voterTag(id);

    int n = scanBox();
    unsigned int lastSeal = (n > 0) ? boxSeal[n - 1] : 0;
    unsigned int seal = nextSeal(lastSeal, picked, tag, code);

    ofstream box("votes.txt", ios::app);
    box << picked << " " << tag << " " << code << " " << seal << endl;
    if (!box)
        return false;
    box.close();
    ofstream reg("voted.txt", ios::app);
    reg << id << " " << code << endl;

    voters[v].voted = true;
    voters[v].receipt = code;
    out.code = code;
    out.seal = seal;
    out.time = currentTime();
    return true;
}

ReceiptStatus verifyReceipt(const string& id, int code) {
    int b = findValidBallot(id);
    if (b != -1 && boxReceipt[b] == code)
        return RECEIPT_VALID;
    if (b == -1 && inLog(id))
        return RECEIPT_NOT_COUNTED;
    return RECEIPT_NOT_FOUND;
}

Audit auditBox() {
    Audit a;
    int n = scanBox();
    a.damaged = 0;
    for (int i = 0; i < n; i++)
        if (boxBad[i])
            a.damaged++;

    string ids[MAXB];
    string names[MAXB];
    int regs = readLog(ids);
    a.ballots = n;
    a.logEntries = regs;
    a.missing = countMissing(n, ids, regs, names);
    a.latestSeal = (n > 0) ? boxSeal[n - 1] : 0;
    a.safe = (a.damaged == 0 && a.missing == 0 && n == regs);
    return a;
}

vector<string> tamperReport() {
    int n = scanBox();
    string ids[MAXB];
    string names[MAXB];
    int regs = readLog(ids);

    vector<string> lines;
    string when = currentTime();
    ofstream logFile("tamper_log.txt", ios::app);
    lines.push_back("------ TAMPER REPORT (" + when + ") ------");
    logFile << "Tamper report created at " << when << endl;

    int problems = 0;
    for (int i = 0; i < n; i++) {
        if (boxBad[i]) {
            problems++;
            int v = findByTag(boxTag[i]);
            string who = (v == -1) ? "unknown voter (voter code was changed)" : voters[v].name + " (ID " + voters[v].id + ")";
            string why = "vote or seal was changed";
            if (boxWhy[i] == 2)
                why = "second ballot from the same voter (double vote)";
            else if (boxWhy[i] == 3)
                why = "voter code is not registered";
            lines.push_back("Ballot #" + to_string(i + 1) + " is DAMAGED: " + why + ".");
            lines.push_back("   Ballot belongs to: " + who);
            lines.push_back("   Status: QUARANTINED (not counted)");
            logFile << "Ballot #" << i + 1 << " damaged (" << why << "). Belongs to: " << who << endl;
        }
    }

    int missing = countMissing(n, ids, regs, names);
    if (missing > 0) {
        problems++;
        lines.push_back(to_string(missing) + " ballot(s) were DELETED from votes.txt.");
        lines.push_back("   Voters whose ballot is missing:");
        logFile << missing << " ballot(s) deleted. Missing for:";
        for (int i = 0; i < missing; i++) {
            lines.push_back("      " + names[i]);
            logFile << " " << names[i] << ";";
        }
        logFile << endl;
    }

    if (n > regs) {
        lines.push_back("The voter log (voted.txt) has fewer entries than the ballot box.");
        lines.push_back("   Double voting is still blocked, because the ballot box itself is checked.");
        logFile << "Voter log shorter than ballot box." << endl;
    }

    if (problems == 0) {
        lines.push_back("No damage found in the ballot box.");
    }
    else {
        lines.push_back("");
        lines.push_back("The affected voters may vote again. The program shows WHICH ballot was");
        lines.push_back("changed and WHOSE it is, but it cannot know who edited the file.");
        lines.push_back("Details saved in tamper_log.txt");
    }
    logFile << "--------------------" << endl;
    return lines;
}

void closeElection() {
    electionOpen = false;
    ofstream closed("closed.txt");
    closed << "closed";
}

int recount() {
    int n = scanBox();
    int damaged = 0;
    for (int i = 0; i < TOTAL; i++)
        candidates[i].votes = 0;
    for (int i = 0; i < n; i++) {
        if (boxBad[i])
            damaged++;
        else
            candidates[boxCand[i]].votes++;
    }
    return damaged;
}
