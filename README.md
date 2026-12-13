# Electronic Voting System (C++)

A console-based electronic voting application written in C++ for the **Computer Programming** course (BS(IT)-1A, Fall 2026), submitted to **Dr. Muhammad Asif**.

**Group members**
- Abeeha Ihsan (01-135262-005)
- Zainab Safdar (01-135262-054)

## What this project does
Registered voters enter their ID, see the candidates in random order, confirm their choice and get a vote receipt. An admin closes the election with a PIN and the program shows the results and the winner.

## Features
- Main menu and guided step-by-step flow (vote, receipt, ballot box check, results, exit)
- One person, one vote: a registered ID can only vote once
- Candidates shown in a random order on every ballot, to avoid bias
- Vote receipt with a receipt code and time, and a receipt verification option
- **Sealed ballot box:** every ballot is linked to the previous one with a seal number, so an edited ballot is detected
- **Quarantine:** a damaged ballot is not counted, but voting and results continue
- **Tamper report** (admin PIN): shows which ballot was changed and whose it was
- Damaged or missing ballots let that voter vote again
- Admin-only results with a bar chart, vote percentages, winner or tie

## Folder guide
| Folder | Contents |
|---|---|
| `01_Report` | Project report (Word) |
| `02_Presentation` | Presentation slides (PowerPoint) |
| `03_Source_Code` | `ElectronicVoting.cpp` (final program) and `Earlier_Versions` |
| `04_Code_Document` | The three codes in one Word file with headings |
| `05_Output_Screenshots` | Console outputs of all three codes (PDF and PNG images) |
| `06_Demo_Video` | Video of the program running |
| `07_GitHub` | GitHub description, `.gitignore`, upload steps |
| `08_LinkedIn` | LinkedIn post and project text |
| `09_Extra_Documents` | User manual, test cases, how it works, viva questions |

## How to run
**Visual Studio**
1. Create a new *Console App* (C++) project.
2. Paste the contents of `03_Source_Code/ElectronicVoting.cpp` into the main `.cpp` file.
3. Press **Ctrl+F5** to build and run.

**g++ (Linux / macOS / MinGW)**
```
g++ -std=c++17 ElectronicVoting.cpp -o evoting
./evoting
```

## Sample data
- Voter IDs: `1001` to `1008`
- Admin PIN: `1234`
- Candidates: Ahmed Raza, Ayesha Malik, Bilal Hussain, Fatima Zahra

## Files created while running
`votes.txt`, `voted.txt`, `closed.txt` and `tamper_log.txt` are created in the program folder. **Delete them before a fresh election or demo.**

## Known limitations
- The seal is a simple formula, not real cryptography
- Data is stored in plain text files
- Deleting all the files resets the election
- Voters have no passwords and the PIN is fixed in the code
- Ballots carry a voter code, so this is not a fully secret ballot
- The tamper report shows which ballot changed, but cannot know who edited the file

## Technologies
C++ (structs, arrays, functions, pass by reference, file handling, `rand`, `ctime`), Microsoft Visual Studio.
