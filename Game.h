#pragma once
// =====================================================================
//  Game.h  -  THE LOCKER HEIST (CL1004 OOP Semester Project)
//  FILE 1 of 3: every class, struct, enum and template is declared here.
//  Implementations live in Game.cpp, the program entry point in main.cpp.
// =====================================================================
#pragma once



#include <iostream>
#include <string>
#include <exception>
#include <stdexcept>
using namespace std;

// ---------------------------------------------------------------------
//  ENUMERATIONS
//  Enums give readable names to fixed sets of values instead of "magic
//  numbers", which makes the game flow easier to read and maintain.
// ---------------------------------------------------------------------
enum WordRow { Word1 = 0, Word2 = 1 };                       // which Scrabble row a letter belongs to
enum GameState { Menu, Playing, Won, Lost, Exit };           // state of the player in the game
enum MenuChoice {
    NewGame = 1, ViewScoreBoard, ViewAbout,    // entries of the Main Menu
    ViewRules, ExitGame
};

// ---------------------------------------------------------------------
//  CUSTOM EXCEPTIONS
//  GameException derives from std::exception. Every message starts with
//  "HEIST ERROR". Each exception also knows its credibility penalty and
//  whether the failed action still costs a turn, so main() can apply it.
// ---------------------------------------------------------------------
class GameException : public exception
{
protected:
    string message;       // full text shown to the player
    int penalty;          // credibility to subtract (0 = none)
    bool consumesTurn;    // true if the wrong step still uses up a turn
public:
    GameException(const string& msg, int pen = 0, bool turn = false);
    virtual ~GameException() noexcept;
    virtual const char* what() const noexcept;     // overrides std::exception::what
    int getPenalty() const;
    bool usesTurn() const;
};

class InvalidInputException : public GameException {      // bad menu/number/text input
public: InvalidInputException(const string& m) : GameException(m) {}
};
class InputClosedException : public GameException {       // input stream ended (Ctrl+Z / Ctrl+D)
public: InputClosedException() : GameException("Input stream closed.") {}
};
class FileException : public GameException {              // missing or corrupted .txt file
public: FileException(const string& m) : GameException(m) {}
};
class LockedCharacterException : public GameException {   // credibility too low to interview
public: LockedCharacterException(const string& who, int need)
    : GameException(who + " refuses to talk. Credibility of at least " + to_string(need) + " is required.") {
}
};
class InvalidPositionException : public GameException {   // letter position outside the board/rack
public: InvalidPositionException(const string& m, int pen) : GameException(m, pen, true) {}
};
class SlotFilledException : public GameException {        // slot already holds a letter
public: SlotFilledException(const string& m, int pen) : GameException(m, pen, true) {}
};
class RackFullException : public GameException {          // rack has no free slot
public: RackFullException(int pen) : GameException("The tile rack is full.", pen, true) {}
};
class RackEmptyException : public GameException {         // rack has nothing to remove
public: RackEmptyException(int pen) : GameException("The tile rack is empty.", pen, true) {}
};
class IncompleteRowException : public GameException {     // word attempted before the row is full
public: IncompleteRowException(int pen) : GameException("That row is not complete yet. Collect all its letters first.", pen, true) {}
};
class InvalidWordException : public GameException {       // wrong word typed
public: InvalidWordException(int pen) : GameException("That is NOT the correct word.", pen, true) {}
};
class WrongAccusationException : public GameException {   // wrong suspect accused
public: WrongAccusationException(const string& who, int pen)
    : GameException(who + " is innocent! Wrong accusation.", pen, true) {
}
};

// ---------------------------------------------------------------------
//  STRUCTURES
//  Structs are used to group small related data so it can be reused and
//  passed around easily (code reusability).
// ---------------------------------------------------------------------
struct Clue;                     // forward declaration (defined just below)
class Scrabble;                  // forward declarations used by friend functions
class Detective;

struct Tile                      // one slot on the Scrabble board or in a rack
{
    char tileLetter;
    bool filled;
    Tile() : tileLetter(' '), filled(false) {}
    friend ostream& operator<<(ostream& os, const Tile& t);        // prints [A] or [ ]
    friend bool operator==(const Tile& t, const Clue& c);   // compares a tile with a clue letter
};

struct Clue                      // carrier that moves a letter + position from a Location/Character to the Scrabble board
{
    char clueLetter;
    int cluePosition;            // 1-based board position
    WordRow clueRow;
};

struct Location                  // one room of the cottage (gives a letter for Word 1)
{
    string locName;
    char letterClueLoc;
    int boardPosLoc;
    WordRow locRow;
    bool locSearchFlag;
    friend ostream& operator<<(ostream& os, const Location& l);
};

// ---------------------------------------------------------------------
//  FUNCTION TEMPLATE
//  A generic helper that works for int, double, ... (used to keep
//  credibility between 0 and its starting value).
// ---------------------------------------------------------------------
template <typename T>
T clampValue(T value, T low, T high)
{
    if (value < low)  return low;
    if (value > high) return high;
    return value;
}

// ---------------------------------------------------------------------
//  CLASS TEMPLATE: DynamicArray<T>
//  A small generic array that owns heap memory. It implements the
//  "rule of three" (copy constructor, assignment operator, destructor)
//  so copies are DEEP copies. Used by Cottage, Scrabble and TileRack.
//  Templates must live fully in the header to avoid linker errors.
// ---------------------------------------------------------------------
template <typename T>
class DynamicArray
{
private:
    T* data;          // heap block holding the elements
    int length;       // number of valid elements
    int capacity;     // size of the heap block

    void grow()       // doubles the capacity, copying existing elements
    {
        int newCap = (capacity == 0) ? 4 : capacity * 2;
        T* bigger = new T[newCap];
        for (int i = 0; i < length; i++) bigger[i] = data[i];
        delete[] data;
        data = bigger;
        capacity = newCap;
    }
public:
    explicit DynamicArray(int n = 0) : data(new T[n]), length(n), capacity(n) {}   // n default elements

    DynamicArray(const DynamicArray& other)                  // deep copy constructor
        : data(new T[other.capacity]), length(other.length), capacity(other.capacity)
    {
        for (int i = 0; i < length; i++) data[i] = other.data[i];
    }

    DynamicArray& operator=(const DynamicArray& other)       // deep copy assignment
    {
        if (this != &other)
        {
            T* fresh = new T[other.capacity];
            for (int i = 0; i < other.length; i++) fresh[i] = other.data[i];
            delete[] data;
            data = fresh;
            length = other.length;
            capacity = other.capacity;
        }
        return *this;
    }

    ~DynamicArray() { delete[] data; }                       // releases the heap block

    T& operator[](int i)                                     // bounds-checked access (standard exception)
    {
        if (i < 0 || i >= length) throw out_of_range("DynamicArray index out of range");
        return data[i];
    }
    const T& operator[](int i) const
    {
        if (i < 0 || i >= length) throw out_of_range("DynamicArray index out of range");
        return data[i];
    }

    void add(const T& value)                                 // appends, growing if needed
    {
        if (length == capacity) grow();
        data[length++] = value;
    }
    int size() const { return length; }
};

// ---------------------------------------------------------------------
//  Console  -  static utility class (static member functions only).
//  Handles colours, screen clearing and validated keyboard input.
// ---------------------------------------------------------------------
class Console
{
private:
    static bool colorEnabled;                 // false if the terminal cannot show ANSI colours
public:
    static void initialize();                 // prepares the console (enables colours on Windows)
    static void clearScreen();
    static void setColor(const char* ansiCode);
    static void resetColor();
    static void boxTitle(const string& title);                      // prints a boxed heading
    static void pause();                                            // waits for Enter
    static string readLine(const string& prompt);                   // throws InputClosedException on EOF
    static int readChoice(const string& prompt, int low, int high); // validated integer
    static bool readYesNo(const string& prompt);                    // validated Y/N
};

// ---------------------------------------------------------------------
//  TileRack  -  holds the letters the detective has collected.
//  Slot index = board position - 1, so the position is never lost.
// ---------------------------------------------------------------------
class TileRack
{
private:
    DynamicArray<Tile> slots;     // NOTE: earlier raw DMA version is kept commented in Game.cpp
    int count;                    // how many tiles are stored
    int maxSlots;
public:
    TileRack(int capacity = 8);
    TileRack(const TileRack& other);                  // deep copy
    TileRack& operator=(const TileRack& other);       // deep copy
    ~TileRack();
    void addTile(const Clue& c);                      // throws RackFull / InvalidPosition / SlotFilled
    void removeTile(int position);                    // throws RackEmpty / InvalidPosition
    bool isFull() const;
    bool isEmpty() const;
    int getCount() const;
    int getCapacity() const;
    void display() const;                             // shows letter and position
    string toString() const;                          // letters in order, '_' for empty slots
    TileRack operator+(const TileRack& other) const;  // merges two racks with a space between
};

// ---------------------------------------------------------------------
//  Character hierarchy
// ---------------------------------------------------------------------

// Interface (pure virtual only): anything the detective can interview.
class Interviewable
{
public:
    virtual ~Interviewable() {}
    virtual Clue getClue() const = 0;          // letter + position given when interviewed
    virtual int getMinCredibility() const = 0;        // credibility needed to be allowed to interview
};

// Abstract base class of every person in the game.
class Character
{
protected:
    string characterName;
    string characterRole;
    string nationality;
    bool isCulprit;
    static int totalCharacters;                       // static data member: live Character objects
public:
    Character(const string& name = "", const string& role = "",
        const string& nation = "", bool culprit = false);
    virtual ~Character();                             // virtual destructor for safe delete via base pointer
    virtual void display() const = 0;                 // pure virtual: every subclass overrides it
    string getName() const;
    string getRole() const;
    string getNationality() const;
    bool getIsCulprit() const;
    static int getTotalCharacters();                  // static member function

    friend ostream& operator<<(ostream& os, const Character& c);
    friend class GameEngine;                          // engine may set isCulprit directly
};

class Victim : public Character, public Interviewable   // MULTIPLE inheritance
{
private:
    WordRow clueRowChar;
    char letterClueChar;
    int boardPosChar;
public:
    Victim(const string& name, const string& nation, char letter, int pos);
    virtual void display() const;
    virtual Clue getClue() const;
    virtual int getMinCredibility() const;            // 80
};

class Detective : public Character                      // the player
{
private:
    int credibility;
    int turns;                                        // turn count only; the engine increments it
    int startingCredibility;
    TileRack wordRacks[2];                            // composition: rack for Word 1 (7) and Word 2 (8)
public:
    Detective();
    Detective(const string& name, int startCred);
    void startInvestigation(const string& name, int startCred);
    virtual void display() const;
    void loseCredibility(int amount);
    void useTurn();
    int getCredibility() const;
    int getTurns() const;
    void collectClue(const Clue& c);                  // stores the tile in the matching rack
    const TileRack& getRack(WordRow row) const;

    friend void showProgress(const Detective& d, const Scrabble& s);   // friend of TWO classes
};

class Suspect : public Character, public Interviewable  // abstract: getMinCredibility not defined here
{
protected:
    WordRow clueRowChar;
    char letterClueChar;
    int boardPosChar;
public:
    Suspect(const string& name, const string& role, const string& nation, char letter, int pos);
    virtual void display() const;
    virtual Clue getClue() const;
};

// Virtual inheritance from Suspect so PA gets only ONE Suspect sub-object (solves the diamond problem).
class BusinessRelations : virtual public Suspect
{
public:
    BusinessRelations(const string& name, const string& role, const string& nation, char letter, int pos);
    virtual int getMinCredibility() const;            // 50
};

class CloseRelations : virtual public Suspect
{
public:
    CloseRelations(const string& name, const string& role, const string& nation, char letter, int pos);
    virtual int getMinCredibility() const;            // 75
};

class HouseHelp : virtual public Suspect
{
public:
    HouseHelp(const string& name, const string& role, const string& nation, char letter, int pos);
    virtual int getMinCredibility() const;            // 0 (any time)
};

class Cook : public HouseHelp                           // multilevel: Character -> Suspect -> HouseHelp -> Cook
{
public:
    Cook(const string& name, const string& nation, char letter, int pos);
    virtual void display() const;
};
class Guard : public HouseHelp
{
public:
    Guard(const string& name, const string& nation, char letter, int pos);
    virtual void display() const;
};
class Servant : public HouseHelp
{
public:
    Servant(const string& name, const string& nation, char letter, int pos);
    virtual void display() const;
};
class Partner : public BusinessRelations                // used for both Partner 1 and Partner 2
{
public:
    Partner(const string& name, const string& role, const string& nation, char letter, int pos);
    virtual void display() const;
};
class Child : public CloseRelations                     // the owner's teenage child
{
public:
    Child(const string& name, const string& nation, char letter, int pos);
    virtual void display() const;
};
class PA : public BusinessRelations, public CloseRelations   // HYBRID inheritance (diamond)
{
public:
    PA(const string& name, const string& nation, char letter, int pos);
    virtual void display() const;
    virtual int getMinCredibility() const;            // 35 (resolves the ambiguity of the two parents)
};

// ---------------------------------------------------------------------
//  Scrabble  -  the two-row letter board (Row 1 = 7 tiles, Row 2 = 8 tiles).
// ---------------------------------------------------------------------
class Scrabble
{
private:
    DynamicArray<Tile> rows[2];   // jagged: 7 and 8 slots
    string targetWords[2];        // correct words loaded from clue.txt
    bool solved[2];
    int filledCount(WordRow row) const;
public:
    static const int WORD1_LENGTH = 7;
    static const int WORD2_LENGTH = 8;

    Scrabble();
    Scrabble(const Scrabble& other);
    Scrabble& operator=(const Scrabble& other);
    ~Scrabble();

    void reset();
    void loadTargets(const string& w1, const string& w2);
    void placeLetter(const Clue& c);                              // overloaded (1)
    void placeLetter(char letter, int position, WordRow row);     // overloaded (2)
    bool isRowComplete(WordRow row) const;
    string getRowWord(WordRow row) const;
    bool checkWord(WordRow row, const string& guess) const;
    void markSolved(WordRow row);
    bool isSolved(WordRow row) const;
    bool bothSolved() const;
    void display() const;

    friend ostream& operator<<(ostream& os, const Scrabble& s);
    friend void showProgress(const Detective& d, const Scrabble& s);
};

// Friend of Detective AND Scrabble: prints the whole status panel.
void showProgress(const Detective& d, const Scrabble& s);

// ---------------------------------------------------------------------
//  Cottage  -  the seven locations (Word 1 letters).
// ---------------------------------------------------------------------
class Cottage
{
private:
    DynamicArray<Location> locations;   // NOTE: earlier raw DMA version is kept commented in Game.cpp
public:
    Cottage();
    Cottage(const Cottage& other);
    Cottage& operator=(const Cottage& other);
    ~Cottage();
    void loadFromFile(const string& fileName, int culpritColumn);
    int getLocationCount() const;
    bool isSearched(int index) const;
    const Location& getLocation(int index) const;
    Clue peek(int index) const;          // letter + position of a location
    void markSearched(int index);
    void displayMenu() const;
};

// ---------------------------------------------------------------------
//  GameRules  -  values loaded from rules.txt (defaults if missing/corrupt)
// ---------------------------------------------------------------------
class GameRules
{
public:
    int maxTurns;
    int startingCredibility;
    int wrongTurnPenalty;
    int wrongWordPenalty;
    string winCondition;
    string loseCondition;

    GameRules();
    void setDefaults();
    bool loadFromFile(const string& fileName);   // false => defaults were used
    void display() const;
};

// ---------------------------------------------------------------------
//  ScoreBoard  -  persistent leader board (leader/scoreBoard.txt)
// ---------------------------------------------------------------------
class ScoreBoard
{
private:
    const string fileName;       // const data member, set once in the initializer list
public:
    ScoreBoard(const string& file);
    void addScore(const string& detective, bool won, int credibility,
        int turnsLeft, const string& culprit) const;
    void display() const;
};

// ---------------------------------------------------------------------
//  GameEngine  -  Singleton that runs the whole game.
//  Composition: Detective, Cottage, Scrabble, TileRack (destroyed with the engine).
//  Association: ScoreBoard (only used, not owned).
// ---------------------------------------------------------------------
class GameEngine
{
private:
    static GameEngine* instance;               // the one and only engine

    Detective detective;                       // composition
    Cottage cottage;                           // composition
    Scrabble scrabble;                         // composition
    TileRack mergedClue;                       // composition: both racks merged by operator+
    const ScoreBoard* scoreBoard;              // association
    GameRules rules;

    Character* people[8];                      // heap objects, accessed polymorphically
    Interviewable* interviewees[8];
    bool interviewed[8];
    int peopleCount;

    string culpritRole;
    string words[2];
    GameState state;

    GameEngine(const ScoreBoard* board);       // private: singleton
    GameEngine(const GameEngine&);             // copying forbidden (declared, never defined)
    GameEngine& operator=(const GameEngine&);
    ~GameEngine();

    void clearPeople();
    int  loadClues();                          // returns the chosen culprit column (0..6)
    void loadCharacters(int culpritColumn);
    string readDetectiveName();
    void startNewGame();
    void showMainMenu();
    void playTurn();
    void visitLocation();
    void interviewPerson();
    void viewBoard();
    void formWord();
    void accuseSuspect();
    void quitGame();
    void finishGame();
    void showAbout();
    void showRules();
public:
    static GameEngine& getInstance(const ScoreBoard* board = 0);
    static void destroyInstance();

    void showWelcome();
    void step();                               // performs ONE menu action (exceptions escape to main)
    bool isFinished() const;
    bool isPlaying() const;
    void applyPenalty(const GameException& e); // subtracts credibility / uses a turn
};
