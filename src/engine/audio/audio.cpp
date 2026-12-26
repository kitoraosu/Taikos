#include "audio.hpp"
#include "../filesystem/filesystem.hpp"
#include <iostream>
#include <unordered_map>
#include <filesystem>

namespace fs = std::filesystem;

DefaultSounds::DefaultSounds() {
    // don = hitsound1, kat = hitsound2 (переименованы и лежат в Default skin).
    pushSound("hitZ", resolve_asset_path("Skins/Default/taiko-hitnormal.ogg"));
    pushSound("hitX", resolve_asset_path("Skins/Default/taiko-hitclap.ogg"));
}

void DefaultSounds::pushSound(const std::string& key, const fs::path& path) {
    if (checkFileExist(path))
        files.emplace(key, path);
}

std::optional<fs::path> DefaultSounds::getSound(const std::string& key) {
    auto it = files.find(key);
    if (it != files.end()) {
        return it->second;
    }
    return std::nullopt;
}

std::unordered_map<std::string, fs::path> DefaultSounds::getSounds() {
    return files;
}

Sound::Sound(const fs::path& path) : file(0), channel(0) {
    if (!checkFileExist(path)) {
        std::cerr << "Error load Sound: " << path.string() << '\n';
        return;
    }

#ifdef _WIN32
    this->file = BASS_SampleLoad(FALSE, path.wstring().c_str(), 0, 0, 8, BASS_SAMPLE_OVER_POS | BASS_UNICODE);
#else
    this->file = BASS_SampleLoad(FALSE, path.string().c_str(), 0, 0, 8, BASS_SAMPLE_OVER_POS);
#endif

    if (this->file != 0) {
        this->channel = BASS_SampleGetChannel(this->file, FALSE);
    }
}

Sound::~Sound() {
    if (this->file != 0) {
        BASS_SampleFree(this->file);
    }
}

HCHANNEL Sound::getChannel() {
    return this->channel;
}

void Sound::setVolume(float vol) {
    this->volume = std::clamp(vol, 0.0f, 1.0f);
    if (this->file != 0) {
        BASS_SAMPLE info;
        if (BASS_SampleGetInfo(this->file, &info)) {
            info.volume = static_cast<DWORD>(this->volume * 100.0f);
            BASS_SampleSetInfo(this->file, &info);
        }
    }
}

void Sound::play() {
    if (this->file != 0) {
        HCHANNEL ch = BASS_SampleGetChannel(this->file, FALSE);
        if (ch != 0) {
            this->channel = ch;
            // Устанавливаем громкость конкретно для этого запуска канала
            BASS_ChannelSetAttribute(ch, BASS_ATTRIB_VOL, this->volume);
            BASS_ChannelPlay(ch, TRUE);
        }
    }
}

void Sounds::reset() {
    this->sounds.clear();
}

void Sounds::load(const std::string& key, const fs::path& path) {
    this->sounds.emplace(key, std::make_unique<Sound>(path));
}

void Sounds::setVolume(float volume) {
    for (auto& [_, sound] : this->sounds) {
        sound->setVolume(volume);
    }
}

void Sounds::playSound(const std::string& key) {
    auto it = this->sounds.find(key);
    if (it != this->sounds.end()) {
        it->second->play();
    }
}

int Music::get_length() {
    if (!stream) return 0;
    QWORD lenBytes = BASS_ChannelGetLength(stream, BASS_POS_BYTE);
    return static_cast<int>(BASS_ChannelBytes2Seconds(stream, lenBytes) * 1000.0);
}

double Music::get_double_length_S() {
    if (!stream) return 0.0;
    QWORD lenBytes = BASS_ChannelGetLength(stream, BASS_POS_BYTE);
    return BASS_ChannelBytes2Seconds(stream, lenBytes);
}

int Music::get_pos() {
    if (!stream) return 0;
    QWORD posBytes = BASS_ChannelGetPosition(stream, BASS_POS_BYTE);
    return static_cast<int>(BASS_ChannelBytes2Seconds(stream, posBytes) * 1000.0);
}

void Music::reset() {
    if (stream) {
        BASS_StreamFree(stream);
        stream = 0;
    }
    length = 0;
    audioTime = 0.0;
    skipInterpolation = true;
    isPlaying = false;
    initialFreq = 44100.0f;
}

void Music::load(const fs::path& path) {
    reset();
#ifdef _WIN32
    stream = BASS_StreamCreateFile(FALSE, path.wstring().c_str(), 0, 0, BASS_STREAM_AUTOFREE | BASS_UNICODE);
#else
    stream = BASS_StreamCreateFile(FALSE, path.string().c_str(), 0, 0, BASS_STREAM_AUTOFREE);
#endif
    if (!stream) {
        std::cerr << "Failed to load music: " << path.string() << " (BASS error: " << BASS_ErrorGetCode() << ")\n";
        initialFreq = 44100.0f;
    } else {
        BASS_CHANNELINFO info;
        if (BASS_ChannelGetInfo(stream, &info)) {
            initialFreq = static_cast<float>(info.freq);
        } else {
            initialFreq = 44100.0f;
        }
    }
    this->length = get_length();
    this->audioTime = 0.0;
    this->skipInterpolation = true;
    this->isPlaying = false;
}

int Music::GetPos() { 
    return static_cast<int>(audioTime); 
}

double Music::GetSmoothedPos() const {
    return audioTime;
}

int Music::GetLength() { return get_length(); }
int Music::GetLengthD_S() { return static_cast<int>(get_double_length_S()); }

void Music::ResetPos() {
    if (stream) {
        BASS_ChannelSetPosition(stream, 0, BASS_POS_BYTE);
    }
    audioTime = 0.0;
    skipInterpolation = true;
}

void Music::SetPos(double posSeconds) {
    if (stream) {
        QWORD bytes = BASS_ChannelSeconds2Bytes(stream, posSeconds);
        BASS_ChannelSetPosition(stream, bytes, BASS_POS_BYTE);
    }
    audioTime = posSeconds * 1000.0;
    skipInterpolation = true;
}

void Music::Play() {
    if (stream) {
        BASS_ChannelPlay(stream, FALSE);
    }
    isPlaying = true;
    skipInterpolation = true;
}

void Music::Pause() {
    if (stream) {
        BASS_ChannelPause(stream);
    }
    isPlaying = false;
    skipInterpolation = true;
}

void Music::Stop() {
    if (stream) {
        BASS_ChannelStop(stream);
    }
    isPlaying = false;
    skipInterpolation = true;
    reset();
}

void Music::SetVolume(float volume) {
    if (stream) {
        BASS_ChannelSetAttribute(stream, BASS_ATTRIB_VOL, volume);
    }
}

void Music::SetSpeed(float speed) {
    if (stream && initialFreq > 0.0f) {
        float targetFreq = std::clamp(initialFreq * speed, 1000.0f, 384000.0f);
        BASS_ChannelSetAttribute(stream, BASS_ATTRIB_FREQ, targetFreq);
    }
}

bool Music::checkActive() {
    if (!stream) return false;
    return BASS_ChannelIsActive(stream) == BASS_ACTIVE_PLAYING;
}

void Music::update(float dt) {
    if (!stream) {
        audioTime = 0.0;
        return;
    }

    bool active = (BASS_ChannelIsActive(stream) == BASS_ACTIVE_PLAYING);
    if (!active) {
        isPlaying = false;
        QWORD posBytes = BASS_ChannelGetPosition(stream, BASS_POS_BYTE);
        audioTime = BASS_ChannelBytes2Seconds(stream, posBytes) * 1000.0;
        skipInterpolation = true;
        return;
    }

    isPlaying = true;

    // Direct BASS channel position in ms
    QWORD posBytes = BASS_ChannelGetPosition(stream, BASS_POS_BYTE);
    double sourceTime = BASS_ChannelBytes2Seconds(stream, posBytes) * 1000.0;

    // Detect playback rate adjustment (e.g. pitch or frequency changes)
    float currentFreq = initialFreq;
    if (initialFreq > 0.0f) {
        BASS_ChannelGetAttribute(stream, BASS_ATTRIB_FREQ, &currentFreq);
    }
    double rate = (initialFreq > 0.0f) ? (static_cast<double>(currentFreq) / initialFreq) : 1.0;
    if (rate <= 0.0) rate = 1.0;

    double elapsedMs = static_cast<double>(dt) * 1000.0;
    double increase = elapsedMs * rate;

    // osu!-style AudioEngine clock interpolation:
    if (skipInterpolation || audioTime <= 0.0 || sourceTime <= 0.0) {
        audioTime = sourceTime;
        skipInterpolation = false;
    } else {
        double proposedTime = audioTime + increase;
        double diff = proposedTime - sourceTime;

        // Smooth relaxation towards source position (osu! AudioEngine diff / 8)
        proposedTime -= diff / 8.0;
        diff = proposedTime - sourceTime;

        double aimDiff = (rate < 1.0) ? 12.0 : 25.0;

        if (std::abs(diff) > aimDiff * 2.0) {
            // Hard snap if drift is too large (e.g. seek or big hitch)
            audioTime = sourceTime;
        } else if (diff < -aimDiff) {
            // Running behind source
            audioTime += increase * 2.0;
        } else if (diff < aimDiff) {
            // Normal smooth interpolation
            audioTime = proposedTime;
        } else {
            // Running ahead of source
            audioTime += increase * 0.5;
        }
    }
}

// Audio
Audio::Audio() {
    if (!BASS_Init(-1, 44100, 0, nullptr, nullptr)) {
        int err = BASS_ErrorGetCode();
        if (err != BASS_ERROR_ALREADY) {
            std::cerr << "BASS_Init error: " << err << '\n';
        }
    }
}

Audio::~Audio() {
    music.reset();
    sounds.reset();
    BASS_Free();
}

void Audio::playSound(const std::string& key) {
    this->sounds.playSound(key);
}

void Audio::setSoundsVolume(float volume) {
    if (volume < 0.01f) volume = 0.0f;
    this->soundsVolume = std::clamp(volume, 0.0f, 1.0f);
    this->sounds.setVolume(this->soundsVolume);
}

void Audio::upSoundsVol() {
    setSoundsVolume(this->soundsVolume + 0.025f);
}

void Audio::downSoundsVol() {
    setSoundsVolume(this->soundsVolume - 0.025f);
}

void Audio::resetPos() {
    this->music.ResetPos();
}

void Audio::setPos(double pos) {
    this->music.SetPos(pos);
}

void Audio::loadAudio(const fs::path& path) {
    this->music.load(path);
    this->music.SetVolume(this->musicVolume);
    this->sounds.setVolume(this->soundsVolume);
}

void Audio::playAudio() {
    this->pausedAudio = false;
    this->music.Play();
}

void Audio::unPauseAudio() {
    if (this->pausedAudio) {
        this->pausedAudio = false;
        this->music.Play();
    }
}

void Audio::pauseAudio() {
    if (!this->pausedAudio) {
        this->pausedAudio = true;
        this->music.Pause();
    }
}

void Audio::stopAudio() {
    this->pausedAudio = false;
    this->music.Stop();
}

void Audio::setAudioVolume(float volume) {
    if (volume < 0.01f) volume = 0.0f;
    this->musicVolume = std::clamp(volume, 0.0f, 1.0f);
    this->music.SetVolume(this->musicVolume);
}

void Audio::setAudioSpeed(float speed) {
    this->music.SetSpeed(speed);
}

void Audio::upAudioVol() {
    setAudioVolume(this->musicVolume + 0.025f);
}

void Audio::downAudioVol() {
    setAudioVolume(this->musicVolume - 0.025f);
}

void Audio::update(float dt) {
    this->music.update(dt);
}

int Audio::getMusicPos() { return this->music.GetPos(); }
double Audio::getSmoothedMusicPos() const { return this->music.GetSmoothedPos(); }
float Audio::getSoundVolume() { return this->soundsVolume; }
float Audio::getMusicVolume() { return this->musicVolume; }
bool Audio::checkMusicIsActive() { return this->music.checkActive(); }
bool Audio::paused() { return this->pausedAudio; }
int Audio::GetMusicLength() { return music.GetLength(); }
int Audio::GetMusicLengthD_S() { return music.GetLengthD_S(); }

void Audio::loadDefault() {
    for (auto& [key, value] : defaultSounds.getSounds()) {
        sounds.load(key, value);
    }
    setSoundsVolume(soundsVolume);
}
