#ifndef AUDIO_H
#define AUDIO_H

#include "Types.h"
#include <vector>

SoundClip loadSound(const char* file);
void freeSound(SoundClip& clip);
void playSound(const SoundClip& clip, SDL_AudioDeviceID device, std::vector<SDL_AudioStream*>& activeStreams);

#endif
