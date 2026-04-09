#include "Audio.h"

SoundClip loadSound(const char* file) {
    SoundClip clip;
    if (!SDL_LoadWAV(file, &clip.spec, &clip.data, &clip.length)) {
        SDL_Log("Lỗi tải %s: %s", file, SDL_GetError());
    }
    return clip;
}

void freeSound(SoundClip& clip) {
    if (clip.data) {
        SDL_free(clip.data);
        clip.data = nullptr;
    }
}

void playSound(const SoundClip& clip, SDL_AudioDeviceID device, std::vector<SDL_AudioStream*>& activeStreams) {
    if (!clip.data) return;
    SDL_AudioStream* stream = SDL_CreateAudioStream(&clip.spec, NULL);
    if (stream) {
        SDL_BindAudioStream(device, stream);
        SDL_PutAudioStreamData(stream, clip.data, clip.length);
        SDL_FlushAudioStream(stream);
        activeStreams.push_back(stream);
    }
}
