#include "Audio.h"
#include "VectorMath.h"
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

const char* soundFile(int id) {
    static const char* const names[SND_COUNT] = {
        "cue.wav", "ball.wav", "rail.wav", "pocket.wav", "click.wav"
    };
    return names[id];
}

float minGap(int id) {
    switch (id) {
        case SND_BALL:  return 0.035f;
        case SND_RAIL:  return 0.050f;
        case SND_CLICK: return 0.040f;
        default:        return 0.020f;
    }
}

}

AudioManager::AudioManager() : nextVoice(0) {
    for (int i = 0; i < SND_COUNT; ++i) {
        loaded[i] = false;
        cooldown[i] = 0.f;
    }
}

int AudioManager::loadAll() {
    static const char* const folders[] = { "assets/sounds/", "sounds/", "" };
    int count = 0;

    for (int i = 0; i < SND_COUNT; ++i) {
        for (size_t f = 0; f < sizeof(folders) / sizeof(folders[0]) && !loaded[i]; ++f) {
            std::string path = std::string(folders[f]) + soundFile(i);
            loaded[i] = buffers[i].loadFromFile(path);
        }
        if (loaded[i]) ++count;
    }

    if (count < SND_COUNT)
        std::cerr << "Peringatan: " << (SND_COUNT - count)
                  << " berkas suara tidak ditemukan (assets/sounds/*.wav). "
                  << "Permainan tetap berjalan tanpa suara tersebut." << std::endl;
    return count;
}

void AudioManager::setVolume(int percent) {
    sf::Listener::setGlobalVolume(VectorMath::clamp((float)percent, 0.f, 100.f));
}

void AudioManager::update(float dt) {
    for (int i = 0; i < SND_COUNT; ++i) {
        if (cooldown[i] > 0.f) cooldown[i] -= dt;
    }
}

void AudioManager::play(SoundId id, float gain) {
    if (id < 0 || id >= SND_COUNT || !loaded[id]) return;
    if (cooldown[id] > 0.f) return;
    cooldown[id] = minGap(id);

    gain = VectorMath::clamp(gain, 0.f, 1.f);

    sf::Sound* v = 0;
    for (int k = 0; k < VOICES; ++k) {
        sf::Sound& cand = voices[(nextVoice + k) % VOICES];
        if (cand.getStatus() != sf::Sound::Playing) {
            v = &cand;
            nextVoice = (nextVoice + k + 1) % VOICES;
            break;
        }
    }
    if (v == 0) {
        v = &voices[nextVoice];
        nextVoice = (nextVoice + 1) % VOICES;
    }

    v->setBuffer(buffers[id]);
    v->setVolume(gain * 100.f);
    float jitter = (float)(std::rand() % 100) / 100.f;
    v->setPitch(0.94f + 0.12f * jitter);
    v->play();
}
