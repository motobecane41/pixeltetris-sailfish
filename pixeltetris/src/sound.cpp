#include "sound.hpp"
#include <SDL2/SDL.h>
#include <cmath>
#include <vector>
#include <algorithm>

namespace sound {
namespace {
constexpr int rate = 24000;
constexpr int step = 5400; // eighth note
using Clip = std::vector<float>;
Clip tune, effects[Count];
SDL_AudioDeviceID device = 0;
size_t beat = 0, position = 0;
bool playing = false;
const Clip *effect = nullptr;
const Clip *fanfare = nullptr;
size_t fanfarePos = 0;

void note(Clip &clip, int start, int duration, int midi, float gain, bool pulse=false)
{
    double hz = 440 * std::exp2((midi-69)/12.);
    for (int i=0; i<duration; ++i) {
        double phase = i*hz/rate;
        phase -= std::floor(phase);
        double wave = pulse ? (phase < .25 ? 1 : -1./3) : 1-4*std::abs(phase-.5);
        float envelope = std::min({1.f,i/96.f,(duration-i)/360.f})*(1-.65f*i/duration);
        clip[start+i] += gain*envelope*wave;
    }
}

void compose()
{
    // Korobeiniki, traditional Russian tune. Pitches in MIDI semitones.
    struct Tone { int pitch, length; };
    const Tone melody[] = {
        {76,2},{71,1},{72,1},{74,2},{72,1},{71,1},
        {69,2},{69,1},{72,1},{76,2},{74,1},{72,1},
        {71,3},{72,1},{74,2},{76,2},
        {72,2},{69,2},{69,4},
        {74,3},{77,1},{81,2},{79,1},{77,1},
        {76,3},{72,1},{76,2},{74,1},{72,1},
        {71,2},{71,1},{72,1},{74,2},{76,2},
        {72,2},{69,2},{69,4}
    };
    const int roots[] = {52,45,52,45,50,45,52,45};
    int ticks = 0;
    for (auto n : melody) ticks += n.length;
    tune.assign(ticks*step*2,0);
    int t = 0;
    for (int pass=0; pass<2; ++pass) {
        for (auto n : melody) {
            note(tune,t,n.length*step-240,n.pitch,pass ? .084f : .155f,pass);
            if (pass) note(tune,t,n.length*step-300,n.pitch-12,.075f);
            t += n.length*step;
        }
        for (int bar=0; bar<8; ++bar) {
            int root = roots[bar];
            for (int i=0; i<8; ++i) {
                int start = (pass*64+bar*8+i)*step;
                if (i%2 == 0) note(tune,start,step*3/2,root+(i==4?-5:0),.12f);
                else {
                    note(tune,start,step/2,root+12+(root==52?4:3),.045f);
                    note(tune,start,step/2,root+19,.04f);
                }
            }
        }
    }
    auto cue = [](Cue id,int ms,std::initializer_list<int> notes) {
        int length = ms*rate/1000, start = 0;
        effects[id].assign(length*notes.size(),0);
        for (int pitch : notes) {
            note(effects[id],start,length,pitch,id==Move?.09f:.24f);
            start += length;
        }
    };
    cue(Move,28,{68});
    cue(Turn,38,{74,81});
    cue(Hold,54,{79,72});
    cue(Land,50,{48,36});
    cue(Single,75,{76,81});
    cue(Double,78,{72,76,79,84});
    cue(Triple,72,{69,72,76,81,84,88});
    cue(Quad,82,{69,76,81,84,88,84,88,93,93});
    cue(Over,155,{64,60,57,52,45});
}

void SDLCALL mix(void *, Uint8 *stream, int bytes)
{
    auto out = reinterpret_cast<Sint16 *>(stream);
    for (int i=0; i<bytes/2; ++i) {
        float sample = 0;
        if (playing) {
            sample = tune[beat++];
            if (beat == tune.size()) beat = 0;
        }
        if (effect && position < effect->size()) sample += (*effect)[position++];
        if (fanfare && fanfarePos < fanfare->size()) sample += (*fanfare)[fanfarePos++];
        out[i] = Sint16(sample*32767);
    }
}
}

void init()
{
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        SDL_Log("Audio: %s", SDL_GetError());
        return;
    }
    compose();
    SDL_AudioSpec spec{};
    spec.freq = rate;
    spec.format = AUDIO_S16SYS;
    spec.channels = 1;
    spec.samples = 512;
    spec.callback = mix;
    device = SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);
    if (device) SDL_PauseAudioDevice(device,0);
    else SDL_Log("Audio: %s",SDL_GetError());
}

void close()
{
    if (device) SDL_CloseAudioDevice(device);
    device = 0;
}

void play(Cue cue)
{
    if (!device) return;
    SDL_LockAudioDevice(device);
    if (cue >= Single && cue <= Quad) {
        fanfare = &effects[cue];
        fanfarePos = 0;
    } else {
        effect = &effects[cue];
        position = 0;
    }
    SDL_UnlockAudioDevice(device);
}

void music(bool on)
{
    if (!device) return;
    SDL_LockAudioDevice(device);
    playing = on;
    if (!on) effect = fanfare = nullptr;
    SDL_UnlockAudioDevice(device);
}

void stop()
{
    if (!device) return;
    SDL_LockAudioDevice(device);
    playing = false;
    beat = 0;
    effect = fanfare = nullptr;
    SDL_UnlockAudioDevice(device);
}
}
