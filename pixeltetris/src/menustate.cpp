#include "menustate.hpp"

#include <iostream> //debug
#include <vector>

#include <SDL2/SDL.h>

#include "config.hpp"
#include "inputmanager.hpp"
#include "renderer.hpp"
#include "state.hpp"

/*
 * ====================================
 * Public methods start here
 * ====================================
 */

MenuState::MenuState (InputManager *manager) : State (manager) {}

MenuState::~MenuState ()
{
    exit();
}

void MenuState::initialize ()
{
    index = 0;
    title_text = new Texture();
    auto font = Game::getInstance()->mRenderer->mediumFont;
    portraitLabel.loadFromText("Portrait",font,{255,255,255,255});
    landscapeLabel.loadFromText("Landscape",font,{255,255,255,255});
    title_text->loadFromText ("Pixeltetris!", Game::getInstance()->mRenderer->bigFont, config::default_text_color);

    #if defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(__NT__)
    mButtons.push_back(new Button ("../../assets/button-play.png", &Game::pushNewGame, (config::logical_window_width-80)/2, 130));
    mButtons.push_back(new Button ("../../assets/button-options.png", &Game::pushOptions, (config::logical_window_width-80)/2, 180));
    mButtons.push_back(new Button ("../../assets/button-exit.png", &Game::goBack, (config::logical_window_width-80)/2, 230));

    #else
    mButtons.push_back(new Button ("/usr/share/pixeltetris/assets/button-play.png", &Game::pushNewGame, (config::logical_window_width-80)/2, 130));
    mButtons.push_back(new Button ("/usr/share/pixeltetris/assets/button-options.png", &Game::pushOptions, (config::logical_window_width-80)/2, 180));
    mButtons.push_back(new Button ("/usr/share/pixeltetris/assets/button-exit.png", &Game::goBack, (config::logical_window_width-80)/2, 230));
    #endif
}

void MenuState::exit ()
{
    delete title_text;
    for (auto i : mButtons)
    {
        delete i;
    }
}

void MenuState::run ()
{
    update();
    draw();          
}

void MenuState::update ()
{
    while (mInputManager->pollAction() != 0)
    {
        if (mInputManager->isGameExiting())
        {
            nextStateID = STATE_EXIT;
            break;
        }
        switch (mInputManager->getAction())
        {
            case Action::tap:
                if (mInputManager->x >= 225 && mInputManager->x < 415 && mInputManager->y >= 285 && mInputManager->y < 335) {
                    auto renderer = Game::getInstance()->mRenderer;
                    renderer->portrait = !renderer->portrait;
                    return;
                }
                if (mInputManager->x < 245 || mInputManager->x > 395 || mInputManager->y < 120 || mInputManager->y >= 270) break;
                index = (mInputManager->y-120)/50;
                [[fallthrough]];
            case Action::select:
            {
                mButtons[index]->callbackFunction();
                return;
            }

            case Action::move_up:
            {
                if (index > 0)
                {
                    --index;
                }
                break;
            }

            case Action::move_down:
            {
                if (index < mButtons.size()-1)
                {
                    ++index;
                }
                break;
            }
        }
    }
}

void MenuState::draw ()
{
    Game::getInstance()->mRenderer->clearScreen();
    for (auto i : mButtons)
    {
        i->draw();
    }
    title_text->renderCentered(config::logical_window_width/2, 50);
    auto renderer = Game::getInstance()->mRenderer;
    renderer->layout = Renderer::Layout::Menu;
    SDL_Rect toggle{225,285,190,50};
    SDL_SetRenderDrawColor(renderer->mSDLRenderer,47,67,103,255);
    SDL_RenderFillRect(renderer->mSDLRenderer,&toggle);
    (renderer->portrait ? landscapeLabel : portraitLabel).renderCentered(320,310);
    SDL_Rect highlight_box = {mButtons[index]->getX(), mButtons[index]->getY(), mButtons[index]->getWidth(), mButtons[index]->getHeight()};
    SDL_SetRenderDrawBlendMode (Game::getInstance()->mRenderer->mSDLRenderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor (Game::getInstance()->mRenderer->mSDLRenderer, 255, 255, 255, config::transparency_alpha-20);
    SDL_RenderFillRect(Game::getInstance()->mRenderer->mSDLRenderer, &highlight_box);
    SDL_SetRenderDrawBlendMode (Game::getInstance()->mRenderer->mSDLRenderer, SDL_BLENDMODE_NONE);
    Game::getInstance()->mRenderer->updateScreen();
}

void MenuState::addButton (Button *button)
{
    mButtons.push_back(button);
}