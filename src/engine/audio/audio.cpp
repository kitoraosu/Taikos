#include "audio.hpp"
#include "../filesystem/filesystem.hpp"
#include <iostream>
#include <unordered_map>
#include <filesystem>

namespace fs = std::filesystem;

DefaultSounds::DefaultSounds() {
    pushSound("hitZ", resolve_asset_path("assets/hitsound1.ogg"));
    pushSound("hitX", resolve_asset_path("assets/hitsound2.ogg"));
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
    }
    this->length = get_length();
}

int Music::GetPos() { return get_pos(); }
int Music::GetLength() { return get_length(); }
int Music::GetLengthD_S() { return static_cast<int>(get_double_length_S()); }

void Music::ResetPos() {
    if (stream) {
        BASS_ChannelSetPosition(stream, 0, BASS_POS_BYTE);
    }
}

void Music::SetPos(double posSeconds) {
    if (stream) {
        QWORD bytes = BASS_ChannelSeconds2Bytes(stream, posSeconds);
        BASS_ChannelSetPosition(stream, bytes, BASS_POS_BYTE);
    }
}

void Music::Play() {
    if (stream) {
        BASS_ChannelPlay(stream, FALSE);
    }
}

void Music::Pause() {
    if (stream) {
        BASS_ChannelPause(stream);
    }
}

void Music::Stop() {
    if (stream) {
        BASS_ChannelStop(stream);
    }
    reset();
}

void Music::SetVolume(float volume) {
    if (stream) {
        BASS_ChannelSetAttribute(stream, BASS_ATTRIB_VOL, volume);
    }
}

bool Music::checkActive() {
    if (!stream) return false;
    return BASS_ChannelIsActive(stream) == BASS_ACTIVE_PLAYING;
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

void Audio::upAudioVol() {
    setAudioVolume(this->musicVolume + 0.025f);
}

void Audio::downAudioVol() {
    setAudioVolume(this->musicVolume - 0.025f);
}

int Audio::getMusicPos() { return this->music.GetPos(); }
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
