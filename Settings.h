#ifndef SETTINGS_H
#define SETTINGS_H

struct Settings {
    int volume;
    bool aimGuide;

    Settings() : volume(70), aimGuide(true) {}
};

#endif
