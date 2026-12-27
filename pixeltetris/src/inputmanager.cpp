#include "game.hpp"
#include "inputmanager.hpp"

#include <iostream> // debug

/*
 * ====================================
 * Public methods start here
 * ====================================
 */

InputManager::InputManager ()
{
    quit_game = false;
    action = Action::stay_idle;
}

// Clears all events in the event queue
void InputManager::clearEventQueue ()
{
    SDL_Event event;
    while (SDL_PollEvent(&event) != 0)
    {
        
    }
}

Action InputManager::getAction ()
{
    return action;
}

bool InputManager::isGameExiting ()
{
    return quit_game;
}

// Polls from keyboard and gets the corresponding action; Returns false if all actions have been polled
bool InputManager::pollAction ()
{
    SDL_Event event;
    if (SDL_PollEvent(&event) != 0)
    {
        action = Action::stay_idle;
        if (event.type == SDL_FINGERDOWN) {
            pointer = event.tfinger.fingerId;
            Game::getInstance()->mRenderer->mapTouch(event.tfinger.x, event.tfinger.y, x, y);
            action = Action::tap;
        } else if (event.type == SDL_FINGERUP) {
            pointer = event.tfinger.fingerId;
            Game::getInstance()->mRenderer->mapTouch(event.tfinger.x, event.tfinger.y, x, y, false);
            action = Action::release;
        } else if (event.type == SDL_MOUSEBUTTONUP && event.button.which != SDL_TOUCH_MOUSEID) {
            pointer = 0;
            action = Action::release;
        } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.which != SDL_TOUCH_MOUSEID) {
            pointer = 0;
            int w, h;
            SDL_GetWindowSize(SDL_GetWindowFromID(event.button.windowID), &w, &h);
            Game::getInstance()->mRenderer->mapTouch(float(event.button.x)/w, float(event.button.y)/h, x, y);
            action = Action::tap;
        } else if (event.type == SDL_CONTROLLERDEVICEADDED && !pad) {
            pad = SDL_GameControllerOpen(event.cdevice.which);
        } else if (event.type == SDL_CONTROLLERDEVICEREMOVED && pad && !SDL_GameControllerGetAttached(pad)) {
            SDL_GameControllerClose(pad);
            pad = nullptr;
        } else if (event.type == SDL_CONTROLLERBUTTONDOWN) {
            switch (event.cbutton.button) {
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT: action = Action::move_left; break;
                case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: action = Action::move_right; break;
                case SDL_CONTROLLER_BUTTON_DPAD_UP: action = Action::move_up; break;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN: action = Action::move_down; break;
                case SDL_CONTROLLER_BUTTON_A: action = Action::select; break;
                case SDL_CONTROLLER_BUTTON_B: action = Action::drop; break;
                case SDL_CONTROLLER_BUTTON_X: action = Action::hold; break;
                case SDL_CONTROLLER_BUTTON_START: action = Action::pause; break;
                case SDL_CONTROLLER_BUTTON_BACK: action = Action::back; break;
            }
        } else if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            action = Action::pause;
        } else
        if (event.type == SDL_QUIT)
        {
            quit_game = true;
        }
        else if (event.type == SDL_KEYDOWN)
        {
            switch (event.key.keysym.sym)
            {
                case SDLK_UP:
                {
                    action = Action::move_up;
                    break;
                }

                case SDLK_DOWN:
                {
                    action = Action::move_down;
                    break;
                }

                case SDLK_LEFT:
                {
                    action = Action::move_left;
                    break;
                }

                case SDLK_RIGHT:
                {
                    action = Action::move_right;
                    break;
                }

                case SDLK_RETURN:
                {
                    action = Action::select;
                    break;
                }

                case SDLK_SPACE:
                {
                    action = Action::drop;
                    break;
                }

                case SDLK_q: case SDLK_ESCAPE:
                {
                    action = Action::back;
                    break;
                }

                case SDLK_c: case SDLK_LSHIFT:
                {
                    action = Action::hold;
                    break;
                }

                case SDLK_x:
                {
                    action = Action::rotate;
                    break;
                }

                case SDLK_p:
                {
                    action = Action::pause;
                    break;
                }

                default:
                {
                    action = Action::stay_idle;
                    break;
                }
            }
        }
        else
        {
            action = Action::stay_idle;
        }
    }
    else
    {
        action = Action::stay_idle;
        return false;
    }
    return true;
}

void InputManager::setExit ()
{
    quit_game = true;
}
InputManager::~InputManager() { if (pad) SDL_GameControllerClose(pad); }
