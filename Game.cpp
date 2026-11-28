// =====================================================================
//  Game.cpp  -  THE LOCKER HEIST (CL1004 OOP Semester Project)
//  FILE 2 of 3: implementation of every class declared in Game.h.
// =====================================================================
#define _CRT_SECURE_NO_WARNINGS          // silences Visual Studio warnings for time functions
#include "Game.h"
#include <fstream>
#include <iomanip>
#include <cstdlib>
#include <ctime>


#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif


// =====================================================================
//  File-local helper functions (not part of any class)
// =====================================================================
namespace
{
    // Removes spaces, tabs and carriage returns from both ends of a string.
    string trimString(const string& s)
    {
        size_t start = 0;
        size_t end = s.size();
        while (start < end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) start++;
        while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) end--;
        return s.substr(start, end - start);
    }

    // Splits a line at '|' into parts[] (at most maxParts). Returns how many parts were found.
    int splitLine(const string& line, string parts[], int maxParts)
    {
        int n = 0;
        string current;
        for (size_t i = 0; i <= line.size(); i++)
        {
            if (i == line.size() || line[i] == '|')
            {
                if (n < maxParts) parts[n] = trimString(current);
                n++;
                current = "";
            }
            else current += line[i];
        }
        return n;
    }

    // Reads the next non-empty line from a file. Returns false at end of file.
    bool readDataLine(ifstream& in, string& line)
    {
        while (getline(in, line))
        {
            line = trimString(line);
            if (!line.empty()) return true;
        }
        return false;
    }

    string toUpperCopy(string s)
    {
        for (size_t i = 0; i < s.size(); i++)
            if (s[i] >= 'a' && s[i] <= 'z') s[i] = (char)(s[i] - 'a' + 'A');
        return s;
    }

    // True if the text is an optionally negative whole number.
    bool isWholeNumber(const string& s)
    {
        if (s.empty()) return false;
        size_t i = (s[0] == '-') ? 1 : 0;
        if (i == s.size()) return false;
        for (; i < s.size(); i++)
            if (s[i] < '0' || s[i] > '9') return false;
        return true;
    }

    // Turns "Dining_Room" into "Dining Room" for display.
    string prettyName(string s)
    {
        for (size_t i = 0; i < s.size(); i++)
            if (s[i] == '_') s[i] = ' ';
        return s;
    }

    // Today's date as DD-MM-YY (used by the score board).
    string todayDate()
    {
        time_t now = time(0);
        tm local;
#ifdef _MSC_VER
        localtime_s(&local, &now);
#else
        local = *localtime(&now);
#endif
        char buffer[16];
        strftime(buffer, sizeof(buffer), "%d-%m-%y", &local);
        return string(buffer);
    }
}

// =====================================================================
//  GameException and friends
// =====================================================================
GameException::GameException(const string& msg, int pen, bool turn)
    : message("HEIST ERROR: " + msg), penalty(pen), consumesTurn(turn) {
}

GameException::~GameException() noexcept {}

const char* GameException::what() const noexcept { return message.c_str(); }
int GameException::getPenalty() const { return penalty; }
bool GameException::usesTurn() const { return consumesTurn; }

// =====================================================================
//  Tile / Location operators
// =====================================================================
ostream& operator<<(ostream& os, const Tile& t)
{
    os << "[" << (t.filled ? t.tileLetter : ' ') << "]";
    return os;
}

// Equality between a tile on the board and a clue letter.
bool operator==(const Tile& t, const Clue& c)
{
    return t.filled && t.tileLetter == c.clueLetter;
}

ostream& operator<<(ostream& os, const Location& l)
{
    os << prettyName(l.locName) << (l.locSearchFlag ? " - Searched" : " - NOT Searched");
    return os;
}

// =====================================================================
//  Console (static utility class)
// =====================================================================
bool Console::colorEnabled = true;

void Console::initialize()
{
#ifdef _WIN32
    // Windows 10+ understands ANSI colours only after this mode flag is switched on.
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    colorEnabled = false;
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode))
        if (SetConsoleMode(h, mode | 0x0004)) colorEnabled = true;   // ENABLE_VIRTUAL_TERMINAL_PROCESSING
#endif
    srand((unsigned)time(0));
}

void Console::clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void Console::setColor(const char* ansiCode) { if (colorEnabled) cout << "\033[" << ansiCode << "m"; }
void Console::resetColor() { if (colorEnabled) cout << "\033[0m"; }

void Console::boxTitle(const string& title)
{
    const int width = 52;
    string line = "+" + string(width, '=') + "+";
    int pad = width - (int)title.size();
    if (pad < 0) pad = 0;
    int left = pad / 2;
    setColor("1;36");
    cout << line << "\n|" << string(left, ' ') << title << string(pad - left, ' ') << "|\n" << line << "\n";
    resetColor();
}

void Console::pause()
{
    cout << "\nPress Enter to continue...";
    string ignore;
    getline(cin, ignore);          // intentionally never throws
}

string Console::readLine(const string& prompt)
{
    cout << prompt;
    string s;
    if (!getline(cin, s)) throw InputClosedException();
    return trimString(s);
}

int Console::readChoice(const string& prompt, int low, int high)
{
    string s = readLine(prompt);
    if (s.empty() || s.size() > 4 || !isWholeNumber(s) || s[0] == '-')
        throw InvalidInputException("Please enter a number between " + to_string(low) + " and " + to_string(high) + ".");
    int value = atoi(s.c_str());
    if (value < low || value > high)
        throw InvalidInputException("Please enter a number between " + to_string(low) + " and " + to_string(high) + ".");
    return value;
}

bool Console::readYesNo(const string& prompt)
{
    string s = readLine(prompt);
    if (s == "Y" || s == "y") return true;
    if (s == "N" || s == "n") return false;
    throw InvalidInputException("Please answer with Y or N.");
}

// =====================================================================
//  Character hierarchy
// =====================================================================
int Character::totalCharacters = 0;     // static member definition

Character::Character(const string& name, const string& role, const string& nation, bool culprit)
    : characterName(name), characterRole(role), nationality(nation), isCulprit(culprit)
{
    totalCharacters++;
}
Character::~Character() { totalCharacters--; }
string Character::getName() const { return characterName; }
string Character::getRole() const { return characterRole; }
string Character::getNationality() const { return nationality; }
bool Character::getIsCulprit() const { return isCulprit; }
int Character::getTotalCharacters() { return totalCharacters; }

ostream& operator<<(ostream& os, const Character& c)
{
    os << c.characterName << " (" << c.characterRole << ", " << c.nationality << ")";
    return os;
}

// ---- Victim ----
Victim::Victim(const string& name, const string& nation, char letter, int pos)
    : Character(name, "Victim", nation), clueRowChar(Word2), letterClueChar(letter), boardPosChar(pos) {
}

void Victim::display() const
{
    cout << "  " << *this << "\n  \"Someone broke into my locker... I only wish I had seen who.\"\n";
}
Clue Victim::getClue() const { Clue c = { letterClueChar, boardPosChar, clueRowChar }; return c; }
int Victim::getMinCredibility() const { return 80; }

// ---- Detective ----
Detective::Detective()
    : Character("Detective", "Detective", "Malay"), credibility(100), turns(0), startingCredibility(100)
{
    wordRacks[0] = TileRack(Scrabble::WORD1_LENGTH);
    wordRacks[1] = TileRack(Scrabble::WORD2_LENGTH);
}

Detective::Detective(const string& name, int startCred)
    : Character(name, "Detective", "Malay"), credibility(startCred), turns(0), startingCredibility(startCred)
{
    wordRacks[0] = TileRack(Scrabble::WORD1_LENGTH);
    wordRacks[1] = TileRack(Scrabble::WORD2_LENGTH);
}

void Detective::startInvestigation(const string& name, int startCred)
{
    characterName = name;
    credibility = startCred;
    startingCredibility = startCred;
    turns = 0;
    wordRacks[0] = TileRack(Scrabble::WORD1_LENGTH);     // fresh empty racks
    wordRacks[1] = TileRack(Scrabble::WORD2_LENGTH);
}

void Detective::display() const
{
    cout << "  Detective " << characterName << " | Credibility: " << credibility << " | Turns used: " << turns << "\n";
}
void Detective::loseCredibility(int amount)
{
    credibility = clampValue(credibility - amount, 0, startingCredibility);   // uses the function template
}
void Detective::useTurn() { turns++; }
int Detective::getCredibility() const { return credibility; }
int Detective::getTurns() const { return turns; }
void Detective::collectClue(const Clue& c) { wordRacks[(int)c.clueRow].addTile(c); }
const TileRack& Detective::getRack(WordRow row) const { return wordRacks[(int)row]; }

// ---- Suspect and its branches ----
Suspect::Suspect(const string& name, const string& role, const string& nation, char letter, int pos)
    : Character(name, role, nation), clueRowChar(Word2), letterClueChar(letter), boardPosChar(pos) {
}

void Suspect::display() const { cout << "  " << *this << "\n"; }
Clue Suspect::getClue() const { Clue c = { letterClueChar, boardPosChar, clueRowChar }; return c; }

// Because Suspect is a VIRTUAL base, the most-derived class (Cook, PA, ...) must construct it itself.
BusinessRelations::BusinessRelations(const string& name, const string& role, const string& nation, char letter, int pos)
    : Suspect(name, role, nation, letter, pos) {
}
int BusinessRelations::getMinCredibility() const { return 50; }

CloseRelations::CloseRelations(const string& name, const string& role, const string& nation, char letter, int pos)
    : Suspect(name, role, nation, letter, pos) {
}
int CloseRelations::getMinCredibility() const { return 75; }

HouseHelp::HouseHelp(const string& name, const string& role, const string& nation, char letter, int pos)
    : Suspect(name, role, nation, letter, pos) {
}
int HouseHelp::getMinCredibility() const { return 0; }

Cook::Cook(const string& name, const string& nation, char letter, int pos)
    : Suspect(name, "Cook", nation, letter, pos), HouseHelp(name, "Cook", nation, letter, pos) {
}
void Cook::display() const
{
    Suspect::display();
    cout << "  \"I was busy in the kitchen all evening. Ask the guests about the pasta!\"\n";
}

Guard::Guard(const string& name, const string& nation, char letter, int pos)
    : Suspect(name, "Guard", nation, letter, pos), HouseHelp(name, "Guard", nation, letter, pos) {
}
void Guard::display() const
{
    Suspect::display();
    cout << "  \"I watched the gate. Nobody strange came in... that I saw.\"\n";
}

Servant::Servant(const string& name, const string& nation, char letter, int pos)
    : Suspect(name, "Servant", nation, letter, pos), HouseHelp(name, "Servant", nation, letter, pos) {
}
void Servant::display() const
{
    Suspect::display();
    cout << "  \"I was serving drinks. I go wherever the master tells me.\"\n";
}

Partner::Partner(const string& name, const string& role, const string& nation, char letter, int pos)
    : Suspect(name, role, nation, letter, pos), BusinessRelations(name, role, nation, letter, pos) {
}
void Partner::display() const
{
    Suspect::display();
    cout << "  \"Business is business. I had nothing to do with that locker.\"\n";
}

Child::Child(const string& name, const string& nation, char letter, int pos)
    : Suspect(name, "Child", nation, letter, pos), CloseRelations(name, "Child", nation, letter, pos) {
}
void Child::display() const
{
    Suspect::display();
    cout << "  \"I'm scared... Please don't tell Father I was in the study!\"\n";
}

PA::PA(const string& name, const string& nation, char letter, int pos)
    : Suspect(name, "PA", nation, letter, pos),
    BusinessRelations(name, "PA", nation, letter, pos),
    CloseRelations(name, "PA", nation, letter, pos) {
}
void PA::display() const
{
    Suspect::display();
    cout << "  \"I am the owner's right hand. I know every secret in this house.\"\n";
}
int PA::getMinCredibility() const { return 35; }

// =====================================================================
//  TileRack
// =====================================================================
/* ---- Earlier raw DMA version (kept as required, replaced by DynamicArray<Tile>) ----
   class TileRack { Tile* slots; int count; int maxSlots; ... };
   TileRack::TileRack(int capacity) : slots(new Tile[capacity]), count(0), maxSlots(capacity) {}
   TileRack::~TileRack() { delete[] slots; }
   -------------------------------------------------------------------------------- */
TileRack::TileRack(int capacity) : slots(capacity), count(0), maxSlots(capacity) {}
TileRack::TileRack(const TileRack& other) : slots(other.slots), count(other.count), maxSlots(other.maxSlots) {}
TileRack& TileRack::operator=(const TileRack& other)
{
    if (this != &other)
    {
        slots = other.slots;          // DynamicArray performs the deep copy
        count = other.count;
        maxSlots = other.maxSlots;
    }
    return *this;
}
TileRack::~TileRack() {}

void TileRack::addTile(const Clue& c)
{
    if (count >= maxSlots) throw RackFullException(0);
    if (c.cluePosition < 1 || c.cluePosition > maxSlots)
        throw InvalidPositionException("Position " + to_string(c.cluePosition) + " does not exist in the rack.", 5);
    if (slots[c.cluePosition - 1].filled)
        throw SlotFilledException("Rack position " + to_string(c.cluePosition) + " is already filled.", 5);
    slots[c.cluePosition - 1].tileLetter = c.clueLetter;
    slots[c.cluePosition - 1].filled = true;
    count++;
}

void TileRack::removeTile(int position)
{
    if (count == 0) throw RackEmptyException(0);
    if (position < 1 || position > maxSlots)
        throw InvalidPositionException("Position " + to_string(position) + " does not exist in the rack.", 5);
    if (!slots[position - 1].filled)
        throw InvalidPositionException("Rack position " + to_string(position) + " is already empty.", 5);
    const Tile blank;                 // const object used as the "empty" value
    slots[position - 1] = blank;
    count--;
}

bool TileRack::isFull() const { return count == maxSlots; }
bool TileRack::isEmpty() const { return count == 0; }
int TileRack::getCount() const { return count; }
int TileRack::getCapacity() const { return maxSlots; }

void TileRack::display() const
{
    if (count == 0) { cout << "(empty)"; return; }
    for (int i = 0; i < maxSlots; i++)
        if (slots[i].filled) cout << "[" << slots[i].tileLetter << "@" << (i + 1) << "] ";
}

string TileRack::toString() const
{
    string s;
    for (int i = 0; i < maxSlots; i++) s += slots[i].filled ? slots[i].tileLetter : '_';
    return s;
}

TileRack TileRack::operator+(const TileRack& other) const
{
    TileRack merged(maxSlots + other.maxSlots + 1);
    int idx = 0;
    for (int i = 0; i < maxSlots; i++) merged.slots[idx++] = slots[i];
    Tile space;
    space.tileLetter = ' ';
    space.filled = true;
    merged.slots[idx++] = space;                         // the space between the two words
    for (int i = 0; i < other.maxSlots; i++) merged.slots[idx++] = other.slots[i];
    merged.count = count + other.count;
    return merged;
}

// =====================================================================
//  Scrabble
// =====================================================================
/* ---- Earlier raw jagged DMA version (kept as required, replaced by DynamicArray<Tile>) ----
   Tile** board = new Tile*[2];
   board[0] = new Tile[7];
   board[1] = new Tile[8];
   ... delete[] board[0]; delete[] board[1]; delete[] board;
   -------------------------------------------------------------------------------------- */
Scrabble::Scrabble()
{
    reset();
}
Scrabble::Scrabble(const Scrabble& other)
{
    for (int i = 0; i < 2; i++)
    {
        rows[i] = other.rows[i];              // deep copy through DynamicArray
        targetWords[i] = other.targetWords[i];
        solved[i] = other.solved[i];
    }
}
Scrabble& Scrabble::operator=(const Scrabble& other)
{
    if (this != &other)
        for (int i = 0; i < 2; i++)
        {
            rows[i] = other.rows[i];
            targetWords[i] = other.targetWords[i];
            solved[i] = other.solved[i];
        }
    return *this;
}
Scrabble::~Scrabble() {}

void Scrabble::reset()
{
    rows[0] = DynamicArray<Tile>(WORD1_LENGTH);
    rows[1] = DynamicArray<Tile>(WORD2_LENGTH);
    targetWords[0] = targetWords[1] = "";
    solved[0] = solved[1] = false;
}

void Scrabble::loadTargets(const string& w1, const string& w2)
{
    if ((int)w1.size() != WORD1_LENGTH || (int)w2.size() != WORD2_LENGTH)
        throw FileException("clue.txt: Word_1 must have 7 letters and Word_2 must have 8 letters.");
    targetWords[0] = toUpperCopy(w1);
    targetWords[1] = toUpperCopy(w2);
}

void Scrabble::placeLetter(const Clue& c) { placeLetter(c.clueLetter, c.cluePosition, c.clueRow); }

void Scrabble::placeLetter(char letter, int position, WordRow row)
{
    int r = (int)row;
    if (position < 1 || position > rows[r].size())
        throw InvalidPositionException("Position " + to_string(position) + " is not on the board.", 5);
    if (rows[r][position - 1].filled)
        throw SlotFilledException("Board slot " + to_string(position) + " is already filled.", 5);
    rows[r][position - 1].tileLetter = letter;
    rows[r][position - 1].filled = true;
    Clue check = { letter, position, row };
    if (!(rows[r][position - 1] == check))             // uses operator==(Tile, Clue)
        throw InvalidPositionException("Letter could not be placed correctly.", 5);
}

int Scrabble::filledCount(WordRow row) const
{
    int n = 0;
    for (int i = 0; i < rows[(int)row].size(); i++)
        if (rows[(int)row][i].filled) n++;
    return n;
}
bool Scrabble::isRowComplete(WordRow row) const { return filledCount(row) == rows[(int)row].size(); }

string Scrabble::getRowWord(WordRow row) const
{
    string w;
    for (int i = 0; i < rows[(int)row].size(); i++)
        w += rows[(int)row][i].filled ? rows[(int)row][i].tileLetter : '_';
    return w;
}

bool Scrabble::checkWord(WordRow row, const string& guess) const
{
    return isRowComplete(row) && toUpperCopy(guess) == getRowWord(row) && toUpperCopy(guess) == targetWords[(int)row];
}
void Scrabble::markSolved(WordRow row) { solved[(int)row] = true; }
bool Scrabble::isSolved(WordRow row) const { return solved[(int)row]; }
bool Scrabble::bothSolved() const { return solved[0] && solved[1]; }

void Scrabble::display() const
{
    cout << "  Scrabble Board:\n";
    for (int r = 0; r < 2; r++)
    {
        cout << "   Word " << (r + 1) << ": ";
        for (int i = 0; i < rows[r].size(); i++)
        {
            if (rows[r][i].filled) Console::setColor("1;33");
            cout << rows[r][i] << " ";
            Console::resetColor();
        }
        if (solved[r]) { Console::setColor("1;32"); cout << " SOLVED"; Console::resetColor(); }
        else if (isRowComplete((WordRow)r)) { Console::setColor("1;32"); cout << " COMPLETE"; Console::resetColor(); }
        cout << "\n";
    }
}

ostream& operator<<(ostream& os, const Scrabble& s)
{
    for (int r = 0; r < 2; r++)
    {
        os << "Word " << (r + 1) << ": ";
        for (int i = 0; i < s.rows[r].size(); i++) os << s.rows[r][i] << " ";
        os << "\n";
    }
    return os;
}

// Friend of Detective and Scrabble: reads private data of both to print the status panel.
void showProgress(const Detective& d, const Scrabble& s)
{
    cout << "\n";
    Console::setColor("1;35");
    cout << "================ STATUS ================\n";
    Console::resetColor();
    cout << "  Detective: " << d.characterName << "\n";
    cout << "  Credibility: " << d.credibility << " | Turns used: " << d.turns << "\n";
    cout << "  Rack 1 (Word 1): "; d.wordRacks[0].display(); cout << "\n";
    cout << "  Rack 2 (Word 2): "; d.wordRacks[1].display(); cout << "\n";
    for (int r = 0; r < 2; r++)
    {
        cout << "  Word " << (r + 1) << " progress: " << s.filledCount((WordRow)r) << "/" << s.rows[r].size();
        if (s.solved[r]) cout << " (solved)";
        cout << "\n";
    }
    s.display();
    Console::setColor("1;35");
    cout << "========================================\n";
    Console::resetColor();
}

// =====================================================================
//  Cottage
// =====================================================================
/* ---- Earlier raw DMA version (kept as required, replaced by DynamicArray<Location>) ----
   Location* locations = new Location[7];
   Cottage::~Cottage() { delete[] locations; }
   ------------------------------------------------------------------------------------ */
Cottage::Cottage() : locations(7)
{
    for (int i = 0; i < 7; i++)
    {
        locations[i].locName = "";
        locations[i].letterClueLoc = ' ';
        locations[i].boardPosLoc = i + 1;
        locations[i].locRow = Word1;
        locations[i].locSearchFlag = false;
    }
}
Cottage::Cottage(const Cottage& other) : locations(other.locations) {}
Cottage& Cottage::operator=(const Cottage& other)
{
    if (this != &other) locations = other.locations;
    return *this;
}
Cottage::~Cottage() {}

void Cottage::loadFromFile(const string& fileName, int culpritColumn)
{
    ifstream in(fileName.c_str());
    if (!in) throw FileException(fileName + " was not found.");
    string line;
    if (!readDataLine(in, line)) throw FileException(fileName + " is empty.");   // header line
    DynamicArray<Location> fresh(7);
    for (int i = 0; i < 7; i++)
    {
        if (!readDataLine(in, line)) throw FileException(fileName + " is corrupted: expected 7 locations.");
        string parts[9];
        int n = splitLine(line, parts, 9);
        int letterIndex = 2 + culpritColumn;
        if (n != 9 || !isWholeNumber(parts[1]) || parts[letterIndex].size() != 1 || parts[0].empty())
            throw FileException(fileName + " is corrupted at line " + to_string(i + 2) + ".");
        fresh[i].locName = parts[0];
        fresh[i].boardPosLoc = atoi(parts[1].c_str());
        fresh[i].letterClueLoc = parts[letterIndex][0];
        fresh[i].locRow = Word1;
        fresh[i].locSearchFlag = false;
    }
    locations = fresh;
}

int Cottage::getLocationCount() const { return locations.size(); }
bool Cottage::isSearched(int index) const { return locations[index].locSearchFlag; }
const Location& Cottage::getLocation(int index) const { return locations[index]; }

Clue Cottage::peek(int index) const
{
    if (index < 0 || index >= locations.size()) throw InvalidPositionException("No such location.", 5);
    Clue c = { locations[index].letterClueLoc, locations[index].boardPosLoc, locations[index].locRow };
    return c;
}
void Cottage::markSearched(int index) { locations[index].locSearchFlag = true; }

void Cottage::displayMenu() const
{
    cout << "\n====== Location Menu ======\n";
    for (int i = 0; i < locations.size(); i++)
    {
        cout << "[" << (i + 1) << "] " << prettyName(locations[i].locName) << " - ";
        if (locations[i].locSearchFlag) { Console::setColor("1;32"); cout << "Searched"; }
        else { Console::setColor("1;31"); cout << "NOT Searched"; }
        Console::resetColor();
        cout << "\n";
    }
    cout << "[0] Back\n===========================\n";
}

// =====================================================================
//  GameRules
// =====================================================================
GameRules::GameRules() { setDefaults(); }

void GameRules::setDefaults()
{
    maxTurns = 25;
    startingCredibility = 100;
    wrongTurnPenalty = 5;
    wrongWordPenalty = 10;
    winCondition = "Accuse_Correct_Culprit";
    loseCondition = "Credibility_Zero_Or_Turns_Exhausted";
}

bool GameRules::loadFromFile(const string& fileName)
{
    ifstream in(fileName.c_str());
    if (!in) { setDefaults(); return false; }
    GameRules temp;
    string line;
    int found = 0;
    while (readDataLine(in, line))
    {
        size_t eq = line.find('=');
        if (eq == string::npos) { setDefaults(); return false; }
        string key = trimString(line.substr(0, eq));
        string value = trimString(line.substr(eq + 1));
        if (key == "Max_Turns" || key == "Starting_Credibility" || key == "Every_Wrong_Turn" || key == "Every_Wrong_Word")
        {
            if (!isWholeNumber(value)) { setDefaults(); return false; }
            int v = atoi(value.c_str());
            if (v < 0) v = -v;                               // file stores penalties as negative numbers
            if (key == "Max_Turns") temp.maxTurns = v;
            else if (key == "Starting_Credibility") temp.startingCredibility = v;
            else if (key == "Every_Wrong_Turn") temp.wrongTurnPenalty = v;
            else temp.wrongWordPenalty = v;
            found++;
        }
        else if (key == "Win_Condition") { temp.winCondition = value; found++; }
        else if (key == "Lose_Condition") { temp.loseCondition = value; found++; }
    }
    if (found < 6 || temp.maxTurns <= 0 || temp.startingCredibility <= 0) { setDefaults(); return false; }
    *this = temp;
    return true;
}

void GameRules::display() const
{
    cout << "  Maximum turns         : " << maxTurns << "\n";
    cout << "  Starting credibility  : " << startingCredibility << "\n";
    cout << "  Every wrong turn      : -" << wrongTurnPenalty << " credibility\n";
    cout << "  Every wrong word      : -" << wrongWordPenalty << " credibility\n";
    cout << "  Win condition         : " << prettyName(winCondition) << "\n";
    cout << "  Lose condition        : " << prettyName(loseCondition) << "\n";
    cout << "  Interview limits      : Victim >= 80, Child >= 75, Partners >= 50, PA >= 35, House help any time\n";
    cout << "  Viewing the board is free (no turn used).\n";
}

// =====================================================================
//  ScoreBoard
// =====================================================================
ScoreBoard::ScoreBoard(const string& file) : fileName(file) {}

void ScoreBoard::addScore(const string& detective, bool won, int credibility, int turnsLeft, const string& culprit) const
{
    // Make sure the previous last line ends with a newline before appending.
    bool needsNewline = false;
    {
        ifstream check(fileName.c_str(), ios::binary);
        if (check)
        {
            check.seekg(0, ios::end);
            if (check.tellg() > 0)
            {
                check.seekg(-1, ios::end);
                char last = 0;
                check.get(last);
                needsNewline = (last != '\n');
            }
        }
    }
    ofstream out(fileName.c_str(), ios::app);
    if (!out) throw FileException("Could not write to " + fileName + ". Make sure the 'leader' folder exists.");
    if (needsNewline) out << "\n";
    string cleanCulprit = culprit;
    for (size_t i = 0; i < cleanCulprit.size(); i++)
        if (cleanCulprit[i] == ' ') cleanCulprit[i] = '_';
    out << detective << "|" << (won ? "WIN" : "LOSE") << "|" << credibility << "|"
        << setw(2) << setfill('0') << turnsLeft << setfill(' ') << "|" << cleanCulprit << "|" << todayDate() << "\n";
}

void ScoreBoard::display() const
{
    ifstream in(fileName.c_str());
    if (!in) throw FileException(fileName + " was not found.");
    string line;
    if (!readDataLine(in, line)) throw FileException(fileName + " is empty or corrupted.");
    Console::boxTitle("LEADER / SCORE BOARD");
    cout << left << setw(16) << "Detective" << setw(8) << "Result" << setw(13) << "Credibility"
        << setw(11) << "Turns Left" << setw(12) << "Culprit" << "Date\n";
    cout << string(70, '-') << "\n";
    int rowsShown = 0;
    while (readDataLine(in, line))
    {
        string p[6];
        if (splitLine(line, p, 6) != 6) throw FileException(fileName + " is corrupted (bad line: " + line + ").");
        if (p[1] == "WIN") Console::setColor("1;32"); else Console::setColor("1;31");
        cout << left << setw(16) << p[0] << setw(8) << p[1] << setw(13) << p[2]
            << setw(11) << p[3] << setw(12) << p[4] << p[5] << "\n";
        Console::resetColor();
        rowsShown++;
    }
    if (rowsShown == 0) cout << "No games recorded yet.\n";
}

// =====================================================================
//  GameEngine (Singleton)
// =====================================================================
GameEngine* GameEngine::instance = 0;

GameEngine::GameEngine(const ScoreBoard* board)
    : mergedClue(Scrabble::WORD1_LENGTH + Scrabble::WORD2_LENGTH + 1), scoreBoard(board),
    peopleCount(0), state(Menu)
{
    for (int i = 0; i < 8; i++) { people[i] = 0; interviewees[i] = 0; interviewed[i] = false; }
}

GameEngine::~GameEngine() { clearPeople(); }

GameEngine& GameEngine::getInstance(const ScoreBoard* board)
{
    if (instance == 0)
    {
        if (board == 0) throw logic_error("GameEngine needs a ScoreBoard the first time.");
        instance = new GameEngine(board);
    }
    return *instance;
}

void GameEngine::destroyInstance()
{
    delete instance;
    instance = 0;
}

void GameEngine::clearPeople()
{
    for (int i = 0; i < 8; i++)
    {
        delete people[i];                  // virtual destructor frees the real derived object
        people[i] = 0;
        interviewees[i] = 0;
        interviewed[i] = false;
    }
    peopleCount = 0;
}

bool GameEngine::isFinished() const { return state == Exit; }
bool GameEngine::isPlaying() const { return state == Playing; }

void GameEngine::applyPenalty(const GameException& e)
{
    if (state != Playing) return;
    if (e.getPenalty() > 0)
    {
        detective.loseCredibility(e.getPenalty());
        Console::setColor("1;31");
        cout << "  Credibility -" << e.getPenalty() << " (now " << detective.getCredibility() << ")\n";
        Console::resetColor();
    }
    if (e.usesTurn()) detective.useTurn();
}

void GameEngine::showWelcome()
{
    Console::clearScreen();
    Console::boxTitle("T H E   L O C K E R   H E I S T");
    cout << "\n  A wealthy business owner hosted a party at their cottage.\n"
        << "  A locker hidden behind a bookshelf in the Study Room was robbed.\n"
        << "  Eight people were present. One of them is the CULPRIT.\n"
        << "  The owner's PA has hired YOU, a private detective, to solve it.\n";
    Console::pause();
}

void GameEngine::showMainMenu()
{
    Console::clearScreen();
    Console::boxTitle("THE LOCKER HEIST - MAIN MENU");
    cout << "   [1] New Game\n   [2] View Leader/Score Board\n   [3] About\n   [4] Rules\n   [5] Exit\n\n";
}

void GameEngine::step()
{
    // Lose conditions are checked before every action.
    if (state == Playing && (detective.getCredibility() <= 0 || detective.getTurns() >= rules.maxTurns))
        state = Lost;

    switch (state)
    {
    case Menu:
    {
        showMainMenu();
        int choice = Console::readChoice("Choice: ", 1, 5);
        switch ((MenuChoice)choice)
        {
        case NewGame:        startNewGame(); break;
        case ViewScoreBoard: Console::clearScreen(); scoreBoard->display(); Console::pause(); break;
        case ViewAbout:      showAbout(); break;
        case ViewRules:      showRules(); break;
        case ExitGame:       state = Exit; cout << "Goodbye, Detective.\n"; break;
        }
        break;
    }
    case Playing: playTurn(); break;
    case Won:
    case Lost:    finishGame(); break;
    case Exit:    break;
    }
}

int GameEngine::loadClues()
{
    ifstream in("clue.txt");
    if (!in) throw FileException("clue.txt was not found.");
    string line;
    if (!readDataLine(in, line)) throw FileException("clue.txt is empty.");
    string roles[7], w1[7], w2[7];
    for (int i = 0; i < 7; i++)
    {
        string p[3];
        if (!readDataLine(in, line) || splitLine(line, p, 3) != 3 || p[0].empty())
            throw FileException("clue.txt is corrupted: expected 7 profiles of Culprit_Role|Word_1|Word_2.");
        roles[i] = p[0]; w1[i] = p[1]; w2[i] = p[2];
    }
    int pick = rand() % 7;                        // random culprit among the 7 suspects
    culpritRole = roles[pick];
    words[0] = w1[pick];
    words[1] = w2[pick];
    scrabble.reset();
    scrabble.loadTargets(words[0], words[1]);      // validates the word lengths
    return pick;
}

void GameEngine::loadCharacters(int culpritColumn)
{
    clearPeople();
    ifstream in("characters.txt");
    if (!in) throw FileException("characters.txt was not found.");
    string line;
    if (!readDataLine(in, line)) throw FileException("characters.txt is empty.");
    for (int i = 0; i < 8; i++)
    {
        string p[12];
        if (!readDataLine(in, line) || splitLine(line, p, 12) != 12 || !isWholeNumber(p[3]) ||
            p[4 + culpritColumn].size() != 1)
            throw FileException("characters.txt is corrupted: expected 8 well-formed lines.");
        int pos = atoi(p[3].c_str());
        char letter = p[4 + culpritColumn][0];
        const string& name = p[0];
        const string& role = p[1];
        const string& nation = p[2];

        // Factory: builds the right derived class; after this everything is used polymorphically.
        if (role == "Victim") { Victim* v = new Victim(name, nation, letter, pos);   people[i] = v; interviewees[i] = v; }
        else if (role == "Cook") { Cook* c = new Cook(name, nation, letter, pos);       people[i] = c; interviewees[i] = c; }
        else if (role == "Guard") { Guard* g = new Guard(name, nation, letter, pos);     people[i] = g; interviewees[i] = g; }
        else if (role == "Servant") { Servant* s = new Servant(name, nation, letter, pos); people[i] = s; interviewees[i] = s; }
        else if (role == "Child") { Child* c = new Child(name, nation, letter, pos);     people[i] = c; interviewees[i] = c; }
        else if (role == "Partner 1" || role == "Partner 2")
        {
            Partner* t = new Partner(name, role, nation, letter, pos); people[i] = t; interviewees[i] = t;
        }
        else if (role == "PA") { PA* a = new PA(name, nation, letter, pos);           people[i] = a; interviewees[i] = a; }
        else throw FileException("characters.txt contains an unknown role: " + role);
        peopleCount++;
    }
    // Mark the culprit (GameEngine is a friend of Character, so it may set isCulprit directly).
    bool found = false;
    for (int i = 1; i < peopleCount; i++)
        if (people[i]->characterRole == culpritRole) { people[i]->isCulprit = true; found = true; }
    if (!found) throw FileException("No character in characters.txt matches the culprit role '" + culpritRole + "'.");
}

string GameEngine::readDetectiveName()
{
    while (true)
    {
        string name = Console::readLine("Enter detective name (no spaces): ");
        if (name.empty()) { cout << "  The name cannot be empty.\n"; continue; }
        if (name.find('|') != string::npos) { cout << "  The character '|' is not allowed.\n"; continue; }
        if (name.find(' ') != string::npos)
        {
            string sep = Console::readLine("  Spaces are not allowed. Replace them with underscore (_) or dot (.)? ");
            if (sep != "_" && sep != ".") { cout << "  Please type _ or .\n"; continue; }
            for (size_t i = 0; i < name.size(); i++)
                if (name[i] == ' ') name[i] = sep[0];
        }
        return name;
    }
}

void GameEngine::startNewGame()
{
    Console::clearScreen();
    Console::boxTitle("THE LOCKER HEIST - NEW GAME");
    bool rulesLoaded = rules.loadFromFile("rules.txt");        // falls back to defaults if missing/corrupt
    int column = loadClues();                                   // picks the culprit
    loadCharacters(column);
    cottage.loadFromFile("locations.txt", column);
    string name = readDetectiveName();
    detective.startInvestigation(name, rules.startingCredibility);
    for (int i = 0; i < 8; i++) interviewed[i] = false;
    mergedClue = TileRack(Scrabble::WORD1_LENGTH + Scrabble::WORD2_LENGTH + 1);
    if (!rulesLoaded) cout << "  (rules.txt missing or corrupt - default rules are being used)\n";
    cout << "\n  A culprit has been secretly chosen. The game begins!\n\n";
    cout << "  Maximum turns: " << rules.maxTurns << " | Starting credibility: " << rules.startingCredibility << "\n";
    cout << "  Win: " << prettyName(rules.winCondition) << " | Lose: " << prettyName(rules.loseCondition) << "\n";
    state = Playing;
    Console::pause();
}

void GameEngine::showAbout()
{
    ifstream in("about.txt");
    if (!in) throw FileException("about.txt was not found.");
    Console::clearScreen();
    string line;
    bool any = false;
    while (getline(in, line)) { cout << line << "\n"; any = true; }
    if (!any) throw FileException("about.txt is empty.");
    Console::pause();
}

void GameEngine::showRules()
{
    bool ok = rules.loadFromFile("rules.txt");
    Console::clearScreen();
    Console::boxTitle("RULES");
    if (!ok) cout << "  (rules.txt missing or corrupt - showing default rules)\n";
    rules.display();
    Console::pause();
}

void GameEngine::playTurn()
{
    showProgress(detective, scrabble);
    cout << "\n==== Game Menu ====\n"
        << "[1] Visit a Location\n[2] Interview a Person\n[3] View Scrabble Board (free - no turn)\n"
        << "[4] Form a Word\n[5] Accuse a Suspect\n[6] Quit\n\n";
    cout << "--- TURN " << (detective.getTurns() + 1) << " of " << rules.maxTurns << " ---\n";
    int choice = Console::readChoice("Choice: ", 1, 6);
    switch (choice)
    {
    case 1: visitLocation(); break;
    case 2: interviewPerson(); break;
    case 3: viewBoard(); break;
    case 4: formWord(); break;
    case 5: accuseSuspect(); break;
    case 6: quitGame(); break;
    }
}

void GameEngine::visitLocation()
{
    cottage.displayMenu();
    int pick = Console::readChoice("Pick: ", 0, cottage.getLocationCount());
    if (pick == 0) return;
    int idx = pick - 1;
    string place = prettyName(cottage.getLocation(idx).locName);
    Clue c = cottage.peek(idx);
    if (cottage.isSearched(idx))
    {
        cout << "\nYou have ALREADY searched the " << place << ".\n";
        if (!Console::readYesNo("Search again? (Y/N): ")) { cout << "Going back.\n"; return; }
        cout << "Letter " << c.clueLetter << " is at position " << c.cluePosition << " of Word 1 (already placed).\n";
        detective.useTurn();
        return;
    }
    cout << "\nYou have NOT searched the " << place << " yet.\n";
    if (!Console::readYesNo("Search? (Y/N): ")) { cout << "Going back.\n"; return; }
    scrabble.placeLetter(c);                 // may throw: nothing else has changed yet
    detective.collectClue(c);
    cottage.markSearched(idx);
    Console::setColor("1;32");
    cout << "Letter " << c.clueLetter << " collected at position " << c.cluePosition << " of Word 1.\nLetter has been placed.\n";
    Console::resetColor();
    detective.useTurn();
}

void GameEngine::interviewPerson()
{
    cout << "\n====== Character Menu ======\n";
    for (int i = 0; i < peopleCount; i++)
    {
        cout << "[" << (i + 1) << "] " << people[i]->getName() << " (" << people[i]->getRole() << ") - ";
        if (interviewed[i]) { Console::setColor("1;32"); cout << "Interviewed"; }
        else { Console::setColor("1;31"); cout << "NOT Interviewed"; }
        Console::resetColor();
        cout << "\n";
    }
    cout << "[0] Back\n============================\n";
    int pick = Console::readChoice("Pick: ", 0, peopleCount);
    if (pick == 0) return;
    int idx = pick - 1;

    if (detective.getCredibility() < interviewees[idx]->getMinCredibility())
        throw LockedCharacterException(people[idx]->getName(), interviewees[idx]->getMinCredibility());

    Clue c = interviewees[idx]->getClue();
    if (interviewed[idx])
    {
        cout << "\nYou have ALREADY interviewed " << people[idx]->getName() << ".\n";
        if (!Console::readYesNo("Interview again? (Y/N): ")) { cout << "Going back.\n"; return; }
        people[idx]->display();                                      // late binding
        cout << "Letter " << c.clueLetter << " is at position " << c.cluePosition << " of Word 2 (already placed).\n";
        detective.useTurn();
        return;
    }
    cout << "\nYou have NOT interviewed " << people[idx]->getName() << " yet.\n";
    if (!Console::readYesNo("Interview? (Y/N): ")) { cout << "Going back.\n"; return; }
    scrabble.placeLetter(c);
    detective.collectClue(c);
    interviewed[idx] = true;
    cout << "\n";
    people[idx]->display();                                          // late binding: each class prints its own dialogue
    Console::setColor("1;32");
    cout << "\nLetter " << c.clueLetter << " collected at position " << c.cluePosition << " of Word 2.\nPlaced.\n";
    Console::resetColor();
    detective.useTurn();
}

void GameEngine::viewBoard()
{
    // Free action: no turn is used. The two racks are merged into one clue with operator+.
    mergedClue = detective.getRack(Word1) + detective.getRack(Word2);
    cout << "\n" << scrabble;
    cout << "Merged clue (Word 1 + space + Word 2): " << mergedClue.toString() << "\n";
    cout << "(Viewing the board is free - no turn used.)\n";
}

void GameEngine::formWord()
{
    cout << "\nWhich row do you want to solve?\n[1] Word 1 (locations)\n[2] Word 2 (people)\n";
    int r = Console::readChoice("Row: ", 1, 2);
    WordRow row = (r == 1) ? Word1 : Word2;
    if (scrabble.isSolved(row)) throw InvalidInputException("That word is already solved.");
    if (!scrabble.isRowComplete(row)) throw IncompleteRowException(rules.wrongTurnPenalty);
    cout << "Row " << r << " shows: " << scrabble.getRowWord(row) << "\n";
    string guess = Console::readLine("Type the word: ");
    if (guess.empty()) throw InvalidInputException("You did not type a word.");
    if (!scrabble.checkWord(row, guess)) throw InvalidWordException(rules.wrongWordPenalty);

    scrabble.markSolved(row);
    detective.useTurn();
    Console::setColor("1;32");
    cout << "Correct! Word " << r << " is " << toUpperCopy(guess) << ".\n";
    Console::resetColor();
    if (scrabble.bothSolved())
    {
        string nation;
        for (int i = 1; i < peopleCount; i++)
            if (people[i]->getIsCulprit()) nation = people[i]->getNationality();
        Console::setColor("1;33");
        cout << "\nBoth words solved:\n  " << words[0] << " + " << words[1] << " = " << nation
            << " -> the " << culpritRole << " is the culprit!\n";
        Console::resetColor();
        cout << "Now use [5] Accuse a Suspect.\n";
    }
}

void GameEngine::accuseSuspect()
{
    cout << "\n====== Suspects ======\n";
    for (int i = 1; i < peopleCount; i++)                       // index 0 is the victim, not a suspect
        cout << "[" << i << "] " << people[i]->getName() << " (" << people[i]->getRole() << ")\n";
    cout << "[0] Back\n======================\n";
    int pick = Console::readChoice("Accuse: ", 0, peopleCount - 1);
    if (pick == 0) return;
    cout << "Accuse: " << people[pick]->getName() << " (" << people[pick]->getRole() << ")\n";
    if (!people[pick]->getIsCulprit())
        throw WrongAccusationException(people[pick]->getName(), rules.wrongTurnPenalty);
    detective.useTurn();
    cout << people[pick]->getName() << " is the culprit!\n";
    state = Won;
}

void GameEngine::quitGame()
{
    if (Console::readYesNo("Quit this investigation and return to the main menu? (Y/N): "))
    {
        cout << "You abandoned the case. No score is recorded.\n";
        Console::pause();
        state = Menu;
    }
}

void GameEngine::finishGame()
{
    bool won = (state == Won);
    string culpritName, culpritRoleText;
    for (int i = 1; i < peopleCount; i++)
        if (people[i]->getIsCulprit()) { culpritName = people[i]->getName(); culpritRoleText = people[i]->getRole(); }
    int turnsUsed = detective.getTurns();
    int turnsLeft = rules.maxTurns - turnsUsed;
    if (turnsLeft < 0) turnsLeft = 0;
    string who = detective.getName();
    int cred = detective.getCredibility();

    cout << "\n";
    Console::setColor(won ? "1;32" : "1;31");
    Console::boxTitle(who + (won ? " WIN!" : " LOSE!"));
    Console::resetColor();
    cout << "  Final credibility: " << cred << " || Turns used: " << turnsUsed
        << " || Culprit: " << culpritRoleText << " " << culpritName << "\n";
    if (!won)
    {
        if (cred <= 0) cout << "  Your credibility ran out.\n"; else cout << "  You ran out of turns.\n";
    }

    state = Menu;                               // set first so a file error cannot trap the game here
    scoreBoard->addScore(who, won, cred, turnsLeft, culpritRoleText);
    cout << "  Result saved to the leader board.\n";
    Console::pause();
}
