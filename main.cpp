// =====================================================================
//  main.cpp  -  THE LOCKER HEIST (CL1004 OOP Semester Project)
//  FILE 3 of 3: program entry point. It starts the singleton GameEngine
//  and is the single place where every exception is caught.
// =====================================================================
#include "Game.h"




int main()
{
    Console::initialize();                                // colours + random seed

    const ScoreBoard board("leader/scoreBoard.txt");      // const object, shared with the engine (association)

    try
    {
        GameEngine& engine = GameEngine::getInstance(&board);
        engine.showWelcome();

        while (!engine.isFinished())
        {
            try
            {
                engine.step();                            // one menu action per loop
            }
            catch (const InputClosedException&)
            {
                break;                                    // input stream ended: leave the game quietly
            }
            catch (const GameException& e)                // all custom HEIST ERROR exceptions
            {
                Console::setColor("1;31");
                cout << "\n" << e.what() << "\n";
                Console::resetColor();
                engine.applyPenalty(e);                   // subtract credibility / use the turn if required
                if (!engine.isPlaying()) Console::pause();
            }
            catch (const exception& e)                    // standard exceptions (out_of_range, bad_alloc, ...)
            {
                Console::setColor("1;31");
                cout << "\nUnexpected error: " << e.what() << "\n";
                Console::resetColor();
                if (!engine.isPlaying()) Console::pause();
            }
        }
    }
    catch (const exception& e)                            // errors while creating the engine
    {
        cout << "Fatal error: " << e.what() << "\n";
    }

    GameEngine::destroyInstance();      // frees the engine and every Character
    system("pause");
    return 0;
}
