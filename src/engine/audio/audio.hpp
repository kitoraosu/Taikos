#pragma once

#include <iostream>
#include <unordered_map>
#include <optional>
#include <memory>
#include <filesystem>
#include <bass.h>

namespace fs = std::filesystem;

class DefaultSounds {
    std::unordered_map<std::string, fs::path> files;
public:
    DefaultSounds();
    void pushSound(const std::string& key, const fs::path& path);
    std::optional<fs::path> getSound(const std::string& key);
    std::unordered_map<std::string, fs::path> getSounds();
};

class Sound {
    HSAMPLE file;
    HCHANNEL channel;
    float volume = 1.0f;
public:
    Sound(const fs::path& path);

    ~Sound();

    HCHANNEL getChannel();

    void setVolume(float volume);

    void play();
};

class Sounds {
    std::unordered_map<std::string, std::unique_ptr<Sound>> sounds;
public:
    Sounds() = default;

    void reset();

    void load(const std::string& key, const fs::path& path);

    void setVolume(float volume);

    void playSound(const std::string& key);
};

class Music {
    HSTREAM stream = 0;
    DWORD fxStream = 0;
    int length = 0;
    float initialFreq = 44100.0f;

    // osu!-style interpolated audio clock
    double audioTime = 0.0;
    bool skipInterpolation = true;
    bool isPlaying = false;

    int get_length();
    double get_double_length_S();
    int get_pos();
public:
    Music() = default;

    void reset();
    void load(const fs::path& path);
    int GetPos();
    double GetSmoothedPos() const;
    int GetLength();
    int GetLengthD_S();
    void ResetPos();
    void SetPos(double pos);
    void Play();
    void Pause();
    void Stop();
    void SetVolume(float volume);
    void SetSpeed(float speed);
    bool checkActive();
    void update(float dt);
};

class Audio {
    Sounds sounds;
    Music music;
    float musicVolume = .1f;
    float soundsVolume = .1f;
    bool pausedAudio = false;

    DefaultSounds defaultSounds;
public:
    Audio();

    ~Audio();

    // Sounds
    void playSound(const std::string& key);

    void setSoundsVolume(float volume);

    void upSoundsVol();

    void downSoundsVol();

    float getSoundVolume();

    void loadDefault();

    // Music
    void resetPos();

    void setPos(double pos);

    void loadAudio(const fs::path& path);

    void playAudio();

    void unPauseAudio();

    void pauseAudio();

    void stopAudio();

    void setAudioVolume(float volume);

    void setAudioSpeed(float speed);

    void upAudioVol();

    void downAudioVol();

    void update(float dt);

    int getMusicPos();

    double getSmoothedMusicPos() const;

    int GetMusicLength();

    int GetMusicLengthD_S();

    float getMusicVolume();

    bool checkMusicIsActive();

    bool paused();
};
