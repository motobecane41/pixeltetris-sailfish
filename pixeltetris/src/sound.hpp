#pragma once
namespace sound {
enum Cue { Move, Turn, Hold, Land, Single, Double, Triple, Quad, Over, Count };
void init();
void close();
void music(bool on);
void play(Cue cue);
void stop();
}
