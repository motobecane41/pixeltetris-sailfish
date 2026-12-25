#include "sound.hpp"
#include "game.hpp"

#include <iostream>

#include <SDL2/SDL.h>
#include "media.hpp"

#include "button.hpp"
#include "config.hpp"
#include "gamestate.hpp"
#include "menustate.hpp"
#include "optionsstate.hpp"
#include "pausedstate.hpp"
#include "state.hpp"

/*
 * ====================================
 * Public methods start here
 * ====================================
 */

Game *Game::getInstance()
{
    if (mInstance == nullptr)
    {
        mInstance = new Game;
    }
    return mInstance;
}

// The function called to initialize everything; Pushes the main menu state to the front
bool Game::initialize()
{
    bool success = true;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0)
    {
        std::cerr << "Could not initialize SDL! SDL_Error: " << SDL_GetError() << '\n';
        success = false;
    }
    else
    {
        mWindow = SDL_CreateWindow(config::window_title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        config::logical_window_width, config::logical_window_height, SDL_WINDOW_FULLSCREEN_DESKTOP);

        if (mWindow == nullptr)
        {
            std::cerr << "Could not create window! SDL_Error: " << SDL_GetError() << '\n';
            success = false;
        }
    }
    if (!success) return false;
    mRenderer = new Renderer;
    mRenderer->initialize(mWindow);
    if (!mRenderer->scene || !mRenderer->mediumFont || !mRenderer->bigFont) return false;

    
    sound::init();
    mManager = new InputManager;

    // Now load the main menu screen
    mMainMenuState = new MenuState(mManager);
    mMainMenuState->initialize();
    pushState(mMainMenuState);
    return success;
}

// Deletes all states loaded, deletes the window and closes all SDL services
void Game::exit ()
{
    sound::close();
    delete mPlayState;
    delete mMainMenuState;
    delete mOptionsState;
    delete mPausedState;
    delete mManager;

    delete mRenderer;

    SDL_DestroyWindow(mWindow);
    mWindow = nullptr;

    closeFonts();
    SDL_Quit();
}

// Main loop of the entire program. Gets the current state and simply runs it
void Game::run ()
{
    if (!mStates.empty())
    {
        mStates.back()->run();
    }
}

// Deletes the current state
void Game::popState ()
{
    if (mStates.back() == mPlayState) sound::stop();
    mStates.pop_back();
}

// Pushes a new state to the front
void Game::pushState (State *state)
{
    mStates.push_back(state);
}

// Deletes the current state and replaces it with a different one
void Game::changeState (State *state)
{
    popState();
    pushState(state);
}

// Pushes a new gamestate state to the front
void Game::pushNewGame ()
{
    delete Game::getInstance()->mPlayState;
    Game::getInstance()->mPlayState = new GameState(Game::getInstance()->mManager);
    Game::getInstance()->mPlayState->initialize();
    Game::getInstance()->pushState(Game::getInstance()->mPlayState);
}

// Pushes the options to the front
void Game::pushOptions ()
{
    delete Game::getInstance()->mOptionsState;
    Game::getInstance()->mOptionsState = new OptionsState(Game::getInstance()->mManager);
    Game::getInstance()->mOptionsState->initialize();
    Game::getInstance()->pushState(Game::getInstance()->mOptionsState);
}

// Pushes the pause menu to the front
void Game::pushPaused ()
{
    delete Game::getInstance()->mPausedState;
    Game::getInstance()->mPausedState = new PausedState (Game::getInstance()->mManager);
    Game::getInstance()->mPausedState->initialize();
    Game::getInstance()->pushState(Game::getInstance()->mPausedState);

}

// Goes back one state (by popping the state in the front)
void Game::goBack ()
{
    Game::getInstance()->popState();
}

// Pops the first 2 states
void Game::goDoubleBack ()
{
    Game::getInstance()->popState();
    Game::getInstance()->popState();
}

bool Game::isGameExiting ()
{
    if (mStates.empty())
    {
        return true;
    }
    else
    {
        return mStates.back()->nextStateID == STATE_EXIT;
    }
}

Game *Game::mInstance = 0;

Game::Game () : mPlayState(nullptr), mOptionsState(nullptr), mPausedState(nullptr) {}