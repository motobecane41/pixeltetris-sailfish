#include <algorithm>
#include "sound.hpp"
#include "gamestate.hpp"

#include <fstream>
#include <cstdio>
#include <cmath>

#include "inputmanager.hpp"
#include "game.hpp"
#include "renderer.hpp"
#include "texture.hpp"
#include "utilities.hpp"

/*
 * ====================================
 * Public methods start here
 * ====================================
 */

GameState::GameState (InputManager *manager) : State (manager) { }

GameState::~GameState ()
{
    exit();
}

void GameState::initialize ()
{
    auto font = Game::getInstance()->mRenderer->mediumFont;
    reserveLabel.loadFromText("HOLD", font, {40,54,78,255});
    nextLabel.loadFromText("NEXT", font, {40,54,78,255});
    if (char *dir = SDL_GetPrefPath("pixeltetris","pixeltetris")) {
        bestPath = std::string(dir) + "highscore";
        SDL_free(dir);
        int saved;
        if (std::ifstream(bestPath) >> saved && saved > 0) best = saved;
    } else SDL_Log("High score: %s", SDL_GetError());
    updateScores();
    currentPhase = GAME_STARTED;
    board = new Board;
    srand(time(0));
    hold_block_first_time = true;
    hold_block_used = false;
    
    // Get random first piece
    nextPiece.piece_type = getRandom(0, 6);
    nextPiece.rotation = 0;                     // Pieces must always start flat according to the offical Tetris guidelines
    createNewPiece(); 
    nextPiece.r = config::next_box_y;
    nextPiece.c = config::next_box_x;

    // Load necessary textures
    countdown_texture = new Texture ();
    gameover_text = new Texture ();
    gameover_text->loadFromText("Game Over!", Game::getInstance()->mRenderer->mediumFont, config::default_text_color);
    tetrominoSprites = new Texture ();
    playfieldFrame = new Texture ();
    #if defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(__NT__)
    tetrominoSprites->loadFromImage("../../assets/tetrominoSprites.png");
    playfieldFrame->loadFromImage("../../assets/playfieldFrame.png");
    #else
    tetrominoSprites->loadFromImage("/usr/share/pixeltetris/assets/tetrominoSprites.png");
    playfieldFrame->loadFromImage("/usr/share/pixeltetris/assets/playfieldFrame.png");
    #endif

    // Create the right clips sprites
    for (int i = 0; i < 7; i++)
    {
        tetrominoSpriteClips[i].x = 16*i;
        tetrominoSpriteClips[i].y = 0;
        tetrominoSpriteClips[i].w = 16;
        tetrominoSpriteClips[i].h = 16;
    }
    for (int i = 0; i < 4; i++)
    {
        playfieldFrameClips[i].x = config::frame_sprite_size*i;
        playfieldFrameClips[i].y = 0;
        playfieldFrameClips[i].w = config::frame_sprite_size;
        playfieldFrameClips[i].h = config::frame_sprite_size;
    }
    game_just_started = true;
}

void GameState::exit ()
{
    delete board;
    delete countdown_texture;
    delete gameover_text;
    delete tetrominoSprites;
    delete playfieldFrame;
}

void GameState::run ()
{
    switch (currentPhase)
    {
        case GAME_STARTED:
        {
            if (game_just_started)
            {
                time_snap1 = SDL_GetTicks();
                game_just_started = false;
            }
            unsigned long long ms_passed = SDL_GetTicks() - time_snap1;
            if (ms_passed < 3000)
            {
                while (mInputManager->pollAction())
                {
                    if (mInputManager->isGameExiting())
                    {
                        nextStateID = STATE_EXIT;
                        break;
                    }
                    if (mInputManager->getAction() == Action::back)
                    {
                        Game::getInstance()->popState();
                        break;                                                  // Pop the state only once even if Action::back is pressed twice
                    }
                }
                Game::getInstance()->mRenderer->clearScreen();
                draw();
                int countdown_time = ceil((3000 - ms_passed)/1000.0);           // The time left on the countdown
                if (countdown_time >= 0)
                {
                    countdown_texture->loadFromText(std::to_string(countdown_time), Game::getInstance()->mRenderer->mediumFont, config::default_text_color);
                    Game::getInstance()->mRenderer->renderTexture(countdown_texture, config::logical_window_width/2, config::logical_window_height/2);
                }
                Game::getInstance()->mRenderer->updateScreen();
            }
            else
            {
                currentPhase = GAME_PLAYING;
                sound::music(true);
                time_snap1 = SDL_GetTicks();
            }
            break;
        }

        case GAME_PLAYING:
        {
            if (mInputManager->isGameExiting())
            {
                nextStateID = STATE_EXIT;
            }
            else if (!isGameOver())
            {
                while (mInputManager->pollAction())
                {
                    if (mInputManager->getAction() == Action::back)
                    {
                        Game::getInstance()->popState();
                        break;                                                // Pop the state only once even if Action::back is pressed twice
                    }
                    else
                    {
                        handleEvent(mInputManager->getAction());
                        if (currentPhase != GAME_PLAYING) return;
                    }
                }
                
                Uint32 now = SDL_GetTicks();
                for (auto &c : controls) {
                    if (!c.pressed || !SDL_TICKS_PASSED(now, c.repeatAt)) continue;
                    if (c.action == Action::move_down || c.action == Action::move_left || c.action == Action::move_right) {
                        c.repeatAt = now + (c.action == Action::move_down ? 48 : 75);
                        handleEvent(c.action);
                    }
                }
                time_snap2 = SDL_GetTicks();
                if (time_snap2 - time_snap1 >= config::wait_time)
                {
                    movePieceDown();
                    time_snap1 = SDL_GetTicks();
                }
                Game::getInstance()->mRenderer->clearScreen();
                draw();
                Game::getInstance()->mRenderer->updateScreen();
            }
            else
            {
                // Here the game has finished
                currentPhase = GAME_FINISHED;
                sound::stop();
                sound::play(sound::Over);
            }
            break;
        }

        case GAME_FINISHED:
        {
            if (!mInputManager->isGameExiting())
            {
                while (mInputManager->pollAction() != 0)
                {
                    if (mInputManager->getAction() == Action::back || mInputManager->getAction() == Action::tap || mInputManager->getAction() == Action::select)
                    {
                        Game::getInstance()->popState();
                        break;                                          // Pop the state only once even if Action::back is pressed twice
                    }
                }
                Game::getInstance()->mRenderer->clearScreen();
                draw();
                Game::getInstance()->mRenderer->renderTexture(gameover_text, 3+config::logical_window_width/2, config::logical_window_height/2);
                Game::getInstance()->mRenderer->updateScreen();
            }
            else
            {
                // Here the game has exited
                nextStateID = STATE_EXIT;
            }
            break;
        }
    }
}

void GameState::update ()
{
    // We don't use this function in this state, the work is done by handleEvent() 
}

void GameState::draw ()
{
    Game::getInstance()->mRenderer->layout = Renderer::Layout::Play;
    drawBoard();
    drawCurrentPiece(currentPiece);
    if (!board->isGameOver() && config::ghost_piece_enabled) drawGhostPiece(currentPiece);
    drawControls();
    if (!hold_block_first_time) drawHoldPiece(holdPiece);
    drawNextPiece(nextPiece);
    if (currentPhase == GAME_PLAYING) drawCelebration();
}

void GameState::drawControls()
{
    auto renderer = Game::getInstance()->mRenderer->mSDLRenderer;
    auto fill = [&](SDL_Rect r, SDL_Color color) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
        SDL_RenderFillRect(renderer, &r);
    };
    auto tile = [&](SDL_Rect r, SDL_Color color) {
        fill({r.x+8,r.y,r.w-16,r.h},color);
        fill({r.x+4,r.y+4,r.w-8,r.h-8},color);
        fill({r.x,r.y+8,r.w,r.h-16},color);
    };
    const SDL_Color panel{227,233,241,255};
    tile({416,22,128,80},panel);
    nextLabel.renderCentered(480,119);
    linesLabel.renderCentered(520,158);
    scoreLabel.renderCentered(120,124);
    bestLabel.renderCentered(120,160);
    for (auto &c : controls) {
        auto r = c.bounds;
        if (c.action == Action::hold) {
            tile(r,hold_block_used ? SDL_Color{211,214,220,255} : panel);
            reserveLabel.renderCentered(75,62);
            continue;
        }
        SDL_Color color{47,67,103,255};
        const char *glyph = nullptr;
        switch (c.action) {
            case Action::move_left: glyph = "0001000" "0011000" "0111111" "1111111" "0111111" "0011000" "0001000"; break;
            case Action::move_right: glyph = "0001000" "0001100" "1111110" "1111111" "1111110" "0001100" "0001000"; break;
            case Action::rotate:
                color = {0,130,119,255};
                glyph = "0011101" "0110111" "1100111" "1000000" "1100011" "0110110" "0011100";
                break;
            case Action::move_down:
                color = {95,76,169,255};
                glyph = "0011100" "0011100" "0011100" "1111111" "0111110" "0011100" "0001000";
                break;
            case Action::pause: glyph = "0000000" "0110110" "0110110" "0110110" "0110110" "0110110" "0000000"; break;
            default: continue;
        }
        tile(r,{25,34,57,255});
        r.h -= 6;
        if (c.pressed) r.y += 6;
        tile(r,color);
        int size = c.action == Action::pause ? 5 : 6;
        for (int i=0; i<49; ++i)
            if (glyph[i]=='1')
                fill({r.x+(r.w-7*size)/2+i%7*size, r.y+(r.h-7*size)/2+i/7*size,size,size},{255,255,255,255});
    }
}

void GameState::resetTouches()
{
    swiping = false;
    for (auto &c : controls) c.pressed = false;
}

/*
 * ====================================
 * Private methods start here
 * ====================================
 */

bool GameState::isGameOver ()
{
    return board->isGameOver();
}

void GameState::createNewPiece ()
{
    currentPiece.piece_type = nextPiece.piece_type;
    currentPiece.rotation = nextPiece.rotation;
    currentPiece.r = currentPiece.getInitialOffsetR();
    currentPiece.c = config::playfield_width / 2 + currentPiece.getInitialOffsetC();

    for (int i = 0; i < 2; i++)
    { 
        currentPiece.r++;
        if (!board->isPositionLegal(currentPiece))
        {
            currentPiece.r--;
        }
    }
    if (currentPiece.piece_type > 1)
    {
            currentPiece.r++;
            if (!board->isPositionLegal(currentPiece))
            {
                currentPiece.r--;
            }
    }

    nextPiece.piece_type = getRandom(0, 6);
    nextPiece.rotation = 0; // Pieces must always start flat according to the offical Tetris guidelines
}

void GameState::checkState ()
{
    board->storePiece(currentPiece);
    resetTouches();
    time_snap1 = SDL_GetTicks();
    auto rows = board->clearFullLines();
    if (rows.empty()) sound::play(sound::Land);
    else {
        clearedRows = rows;
        celebrate();
    }
    if (!board->isGameOver())
    {
        createNewPiece();
    }
    hold_block_used = false;                // We can now use the hold block again
}

void GameState::handleEvent (Action action)
{
    if (action == Action::tap) {
        SDL_Point p{mInputManager->x, mInputManager->y};
        if (p.x >= 242 && p.x < 402 && p.y >= 34 && p.y < 354) {
            origin = p;
            swipeStart = SDL_GetTicks();
            swipeId = mInputManager->pointer;
            swiping = true;
        }
        for (auto &c : controls) {
            if (!SDL_PointInRect(&p, &c.bounds) || c.pressed) continue;
            c.pressed = true;
            c.pointer = mInputManager->pointer;
            c.repeatAt = SDL_GetTicks() + 210;
            action = c.action;
        }
    } else if (action == Action::release) {
        for (auto &c : controls)
            if (c.pointer == mInputManager->pointer) c.pressed = false;
        if (swiping && swipeId == mInputManager->pointer) {
            swiping = false;
            int dy = mInputManager->y - origin.y;
            if (dy >= 48 && dy > abs(mInputManager->x - origin.x) && SDL_GetTicks()-swipeStart < 450)
                action = Action::drop;
        }
    }
    switch(action)
    {
        case Action::move_down:
        {
            currentPiece.r++;
            if (!board->isPositionLegal(currentPiece))
            {
                currentPiece.r--;
                checkState();
            } else sound::play(sound::Move);
            break;
        }

        case Action::move_left:
        {
            currentPiece.c--;
            if (!board->isPositionLegal(currentPiece))
            {
                currentPiece.c++;
            } else sound::play(sound::Move);
            break;
        }

        case Action::move_right:
        {
            currentPiece.c++;
            if (!board->isPositionLegal(currentPiece))
            {
                currentPiece.c--;
            } else sound::play(sound::Move);
            break;
        }

        case Action::drop:
        {
            while (board->isPositionLegal(currentPiece))
            {
                currentPiece.r++;
            }
            currentPiece.r--;
            checkState();
            break;
        }

        case Action::select:
        case Action::move_up:
        case Action::rotate:
        {
            currentPiece.rotation = (currentPiece.rotation + 1) % 4;
            if (!board->isPositionLegal(currentPiece))
            {
                currentPiece.rotation = (currentPiece.rotation + 3) % 4;
            } else sound::play(sound::Turn);
            break;
        }

        case Action::hold:
        {
            if (!hold_block_used) sound::play(sound::Hold);
            resetTouches();
            if (hold_block_first_time)
            {
                holdPiece = Piece(currentPiece);
                holdPiece.rotation = 0;
                createNewPiece();
                hold_block_first_time = false;
                hold_block_used = true;
            }
            else if (!hold_block_used)
            {
                swap(currentPiece, holdPiece);
                holdPiece.rotation = 0;
                currentPiece.r = currentPiece.getInitialOffsetR();
                currentPiece.c = config::playfield_width / 2 + currentPiece.getInitialOffsetC();

                for (int i = 0; i < 2; i++)
                { 
                    currentPiece.r++;
                    if (!board->isPositionLegal(currentPiece))
                    {
                        currentPiece.r--;
                    }
                }
                if (currentPiece.piece_type > 1)
                {
                        currentPiece.r++;
                        if (!board->isPositionLegal(currentPiece))
                        {
                            currentPiece.r--;
                        }
                }
                hold_block_used = true;
            }
            break;
        }

        case Action::pause:
        {
            sound::music(false);
            currentPhase = GAME_STARTED;
            resetTouches();
            game_just_started = true;
            Game::getInstance()->pushPaused();
        }
    }
}

void GameState::movePieceDown ()
{
    currentPiece.r++;
    if (!board->isPositionLegal(currentPiece))
    {
        currentPiece.r--;
        checkState();
    }
}

void GameState::drawBoard ()
{
    for (int i = 0; i < 2*config::true_playfield_height; i++)
    {
        // Left frame
        playfieldFrame->render(config::width_to_playfield - config::frame_sprite_size, config::height_to_playfield + i*config::frame_sprite_size,
            &playfieldFrameClips[0]);
        // Right frame
        playfieldFrame->render(config::width_to_playfield + config::block_size * config::playfield_width - (config::frame_sprite_size -
        config::frame_width), config::height_to_playfield + i*config::frame_sprite_size, &playfieldFrameClips[0]);
    }
    // Then the 2 corners
    playfieldFrame->render(config::width_to_playfield - config::frame_sprite_size, config::height_to_playfield + 
        config::block_size*config::true_playfield_height - (config::frame_sprite_size - config::frame_width), &playfieldFrameClips[2]);
    playfieldFrame->render(config::width_to_playfield + config::block_size * config::playfield_width, config::height_to_playfield + 
        config::block_size*config::true_playfield_height - (config::frame_sprite_size - config::frame_width), &playfieldFrameClips[3]);
    
    for (int i = 0; i < 2*config::playfield_width; i++)
    {
        // And the bottom frame
        playfieldFrame->render(config::width_to_playfield + i*config::frame_sprite_size, config::height_to_playfield +
            config::block_size*config::true_playfield_height, &playfieldFrameClips[1]);
    }

    // Then draw the placed blocks
    for (int row = 0; row < config::playfield_height; row++)
    {
        for (int col = 0; col < config::playfield_width; col++)
        {
            if (!board->isBlockFree(row, col))
            {
                tetrominoSprites->render(config::width_to_playfield + col * config::block_size, config::height_to_playfield +
                (row-(config::playfield_height-config::true_playfield_height))*config::block_size, &tetrominoSpriteClips[board->getTetromino(row, col)]);
            }
        }
    }
}

void GameState::drawCurrentPiece (Piece p)
{
    for (int row = 0; row < config::matrix_blocks; row++)
    {
        for (int col = 0; col < config::matrix_blocks; col++)
        {
            if (p.getBlockType(row, col) != 0)
            {
                tetrominoSprites->render(config::width_to_playfield + (col+p.c) * config::block_size, config::height_to_playfield +
                (row+p.r-(config::playfield_height-config::true_playfield_height)) *config::block_size, &tetrominoSpriteClips[p.piece_type]);
            }
        }
    }
}

void GameState::drawNextPiece (Piece p)
{
    for (int row = 0; row < config::matrix_blocks; row++)
    {
        for (int col = 0; col < config::matrix_blocks; col++)
        {
            if (p.getBlockType(row, col) != 0)
            {
                tetrominoSprites->render(config::next_box_x + col*config::block_size, config::next_box_y + row*config::block_size,
                                        &tetrominoSpriteClips[p.piece_type]);
            }
        }
    }
}

void GameState::drawHoldPiece (Piece p)
{
    for (int row = 0; row < config::matrix_blocks; row++)
    {
        for (int col = 0; col < config::matrix_blocks; col++)
        {
            if (p.getBlockType(row, col) != 0)
            {
                tetrominoSprites->render(config::hold_box_x + col*config::block_size, config::hold_box_y + row*config::block_size,
                                        &tetrominoSpriteClips[p.piece_type]);
            }
        }
    }
}

void GameState::drawGhostPiece (Piece p)
{
    ghostPiece = p;
    while (board->isPositionLegal(ghostPiece))
    {
        ghostPiece.r++;
    }
    ghostPiece.r--;

    tetrominoSprites->setAlphaMode(config::transparency_alpha);  // Change transparency to render the ghost piece

    for (int row = 0; row < config::matrix_blocks; row++)
    {
        for (int col = 0; col < config::matrix_blocks; col++)
        {
            if (ghostPiece.getBlockType(row, col) != 0)
            {
                tetrominoSprites->render(config::width_to_playfield + (col+ghostPiece.c) * config::block_size, config::height_to_playfield +
                (row+ghostPiece.r-(config::playfield_height-config::true_playfield_height))*config::block_size, &tetrominoSpriteClips[ghostPiece.piece_type]);
            }
        }
    }

    tetrominoSprites->setAlphaMode(255); // Don't forget to change it back to normal!
}

int GameState::getRandom (int lower_limit, int upper_limit)
{
    return rand() % (upper_limit - lower_limit + 1) + lower_limit;
}
void GameState::updateScores()
{
    auto font = Game::getInstance()->mRenderer->mediumFont;
    linesLabel.loadFromText("LINES  " + std::to_string(lines), font, {40,54,78,255});
    scoreLabel.loadFromText("SCORE  " + std::to_string(score), font, {0,94,90,255});
    bestLabel.loadFromText("BEST  " + std::to_string(best), font, {123,63,145,255});
}

void GameState::celebrate()
{
    struct Award { int points; sound::Cue cue; };
    static constexpr Award awards[] = {
        {100,sound::Single}, {300,sound::Double}, {500,sound::Triple}, {800,sound::Quad}
    };
    int count = clearedRows.size();
    if (count < 1 || count > 4) return;
    auto award = awards[count-1];
    clearStart = SDL_GetTicks();
    sound::play(award.cue);
    lines += count;
    score += award.points;
    if (score > best) {
        best = score;
        if (!bestPath.empty()) {
            auto temp = bestPath + ".tmp";
            std::ofstream out(temp);
            out << best << '\n';
            out.close();
            if (!out || std::rename(temp.c_str(), bestPath.c_str()) != 0)
                SDL_Log("Cannot save high score to %s", bestPath.c_str());
        }
    }
    updateScores();
    std::string label = count == 4 ? "MAX! " : std::to_string(count) + "x ";
    bonusLabel.loadFromText(label + "+" + std::to_string(award.points),
        Game::getInstance()->mRenderer->mediumFont, {255,255,255,255});
}

void GameState::drawCelebration()
{
    if (clearedRows.empty()) return;
    const int count = clearedRows.size();
    float t = (SDL_GetTicks()-clearStart) / (400.f+145*count);
    if (t >= 1) { clearedRows.clear(); return; }
    auto renderer = Game::getInstance()->mRenderer->mSDLRenderer;
    constexpr SDL_Color palette[] = {{21,194,163,255},{58,136,250,255},
                                     {184,79,237,255},{255,177,28,255}};
    SDL_Rect clip{config::width_to_playfield,config::height_to_playfield,160,320};
    SDL_RenderSetClipRect(renderer,&clip);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    auto paint = [&](SDL_Rect rect, SDL_Color color, float alpha) {
        SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,Uint8(255*alpha));
        SDL_RenderFillRect(renderer,&rect);
    };
    int middle = clip.x+80;
    int centerY = 0;
    for (int row : clearedRows) {
        int y = clip.y + (row-2)*16+8;
        centerY += y;
        if (t < .38f) {
            int radius = int(80*t/.38f);
            paint({middle-radius,y-8,2*radius,16},palette[count-1],1-t/.38f);
            for (int side : {-1,1})
                paint({middle+side*radius-2,y-8,4,16},{255,255,255,255},1);
        }
        // Pixel sparks follow short arcs without consuming the piece generator's RNG.
        for (int i=0; i<6+count*3; ++i) {
            int seed = row*17+i*31;
            int x = clip.x + seed%160 + int((seed%73-36)*t);
            int py = y + int(112*t*t-(65+seed%62+count*14)*t);
            int size = 2+seed%4;
            paint({x,py,size,size},palette[count==4 ? seed%4 : count-1],1-t);
        }
    }
    int y = std::clamp(centerY/count-28-int(t*38),clip.y+24,clip.y+290);
    int w = std::min(156,bonusLabel.getWidth()+14);
    float opacity = std::min(1.f,(1-t)*4);
    paint({middle-w/2,y-17,w,34},{30,38,64,255},opacity);
    paint({middle-w/2,y+15,w,3},palette[count-1],opacity);
    bonusLabel.setAlphaMode(Uint8(255*opacity));
    bonusLabel.renderCentered(middle,y);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    SDL_RenderSetClipRect(renderer,nullptr);
}
