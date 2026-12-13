#ifndef AUDIO_H
#define AUDIO_H

#include <SFML/Audio.hpp>

enum SoundId {
    SND_CUE,
    SND_BALL,
    SND_RAIL,
    SND_POCKET,
    SND_CLICK,
    SND_COUNT
};

class AudioManager {
public:
    AudioManager();

    int loadAll();
    void setVolume(int percent);
    void play(SoundId id, float gain);
    void update(float dt);

private:
    static const int VOICES = 16;

    sf::SoundBuffer buffers[SND_COUNT];
    bool loaded[SND_COUNT];
    float cooldown[SND_COUNT];
    sf::Sound voices[VOICES];
    int nextVoice;
};

#endif
