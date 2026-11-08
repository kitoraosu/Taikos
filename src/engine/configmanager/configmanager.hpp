#pragma once

#include "../filesystem/filesystem.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <iostream>

inline std::string keyToString(sf::Keyboard::Key key) {
    switch (key) {
        case sf::Keyboard::Key::A: return "A";
        case sf::Keyboard::Key::B: return "B";
        case sf::Keyboard::Key::C: return "C";
        case sf::Keyboard::Key::D: return "D";
        case sf::Keyboard::Key::E: return "E";
        case sf::Keyboard::Key::F: return "F";
        case sf::Keyboard::Key::G: return "G";
        case sf::Keyboard::Key::H: return "H";
        case sf::Keyboard::Key::I: return "I";
        case sf::Keyboard::Key::J: return "J";
        case sf::Keyboard::Key::K: return "K";
        case sf::Keyboard::Key::L: return "L";
        case sf::Keyboard::Key::M: return "M";
        case sf::Keyboard::Key::N: return "N";
        case sf::Keyboard::Key::O: return "O";
        case sf::Keyboard::Key::P: return "P";
        case sf::Keyboard::Key::Q: return "Q";
        case sf::Keyboard::Key::R: return "R";
        case sf::Keyboard::Key::S: return "S";
        case sf::Keyboard::Key::T: return "T";
        case sf::Keyboard::Key::U: return "U";
        case sf::Keyboard::Key::V: return "V";
        case sf::Keyboard::Key::W: return "W";
        case sf::Keyboard::Key::X: return "X";
        case sf::Keyboard::Key::Y: return "Y";
        case sf::Keyboard::Key::Z: return "Z";
        case sf::Keyboard::Key::Num0: return "0";
        case sf::Keyboard::Key::Num1: return "1";
        case sf::Keyboard::Key::Num2: return "2";
        case sf::Keyboard::Key::Num3: return "3";
        case sf::Keyboard::Key::Num4: return "4";
        case sf::Keyboard::Key::Num5: return "5";
        case sf::Keyboard::Key::Num6: return "6";
        case sf::Keyboard::Key::Num7: return "7";
        case sf::Keyboard::Key::Num8: return "8";
        case sf::Keyboard::Key::Num9: return "9";
        case sf::Keyboard::Key::Space: return "Space";
        case sf::Keyboard::Key::Enter: return "Enter";
        case sf::Keyboard::Key::Tab: return "Tab";
        case sf::Keyboard::Key::Backspace: return "Backspace";
        case sf::Keyboard::Key::Escape: return "Escape";
        case sf::Keyboard::Key::LShift: return "LShift";
        case sf::Keyboard::Key::RShift: return "RShift";
        case sf::Keyboard::Key::LControl: return "LCtrl";
        case sf::Keyboard::Key::RControl: return "RCtrl";
        case sf::Keyboard::Key::LAlt: return "LAlt";
        case sf::Keyboard::Key::RAlt: return "RAlt";
        case sf::Keyboard::Key::Semicolon: return ";";
        case sf::Keyboard::Key::Comma: return ",";
        case sf::Keyboard::Key::Period: return ".";
        case sf::Keyboard::Key::Slash: return "/";
        case sf::Keyboard::Key::Backslash: return "\\";
        case sf::Keyboard::Key::Left: return "Left";
        case sf::Keyboard::Key::Right: return "Right";
        case sf::Keyboard::Key::Up: return "Up";
        case sf::Keyboard::Key::Down: return "Down";
        default: return "Key_" + std::to_string(static_cast<int>(key));
    }
}

inline sf::Keyboard::Key stringToKey(const std::string& raw) {
    std::string str = trimString(raw);
    if (str.empty()) return sf::Keyboard::Key::Unknown;

    // Direct single letter checks (case-insensitive)
    if (str.size() == 1) {
        char c = static_cast<char>(std::toupper(static_cast<unsigned char>(str[0])));
        if (c >= 'A' && c <= 'Z') {
            return static_cast<sf::Keyboard::Key>(static_cast<int>(sf::Keyboard::Key::A) + (c - 'A'));
        }
        if (c >= '0' && c <= '9') {
            return static_cast<sf::Keyboard::Key>(static_cast<int>(sf::Keyboard::Key::Num0) + (c - '0'));
        }
        if (c == ';') return sf::Keyboard::Key::Semicolon;
        if (c == ',') return sf::Keyboard::Key::Comma;
        if (c == '.') return sf::Keyboard::Key::Period;
        if (c == '/') return sf::Keyboard::Key::Slash;
        if (c == '\\') return sf::Keyboard::Key::Backslash;
    }

    std::string upper = str;
    for (char& ch : upper) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));

    if (upper == "SPACE") return sf::Keyboard::Key::Space;
    if (upper == "ENTER" || upper == "RETURN") return sf::Keyboard::Key::Enter;
    if (upper == "TAB") return sf::Keyboard::Key::Tab;
    if (upper == "BACKSPACE") return sf::Keyboard::Key::Backspace;
    if (upper == "ESCAPE" || upper == "ESC") return sf::Keyboard::Key::Escape;
    if (upper == "LSHIFT" || upper == "SHIFT") return sf::Keyboard::Key::LShift;
    if (upper == "RSHIFT") return sf::Keyboard::Key::RShift;
    if (upper == "LCTRL" || upper == "LCONTROL") return sf::Keyboard::Key::LControl;
    if (upper == "RCTRL" || upper == "RCONTROL") return sf::Keyboard::Key::RControl;
    if (upper == "LALT" || upper == "ALT") return sf::Keyboard::Key::LAlt;
    if (upper == "RALT") return sf::Keyboard::Key::RAlt;
    if (upper == "LEFT") return sf::Keyboard::Key::Left;
    if (upper == "RIGHT") return sf::Keyboard::Key::Right;
    if (upper == "UP") return sf::Keyboard::Key::Up;
    if (upper == "DOWN") return sf::Keyboard::Key::Down;

    if (upper.rfind("KEY_", 0) == 0) {
        try {
            int code = std::stoi(upper.substr(4));
            return static_cast<sf::Keyboard::Key>(code);
        } catch (...) {}
    }

    return sf::Keyboard::Key::Unknown;
}

class ConfigFile {
private:
    fs::path binPath;
    fs::path configPath;

    float HitSoundsVolume = 0.1f;
    float MusicVolume = 0.1f;
    sf::Color KaColour = sf::Color(0, 0, 255, 255);
    sf::Color DonColour = sf::Color(255, 0, 0, 255);
    sf::Color SliderColour = sf::Color(255, 255, 0, 255);
    sf::Color SpinnerColour = sf::Color(255, 0, 255, 255);

    // Custom Keybinds
    sf::Keyboard::Key KeyKatLeft = sf::Keyboard::Key::D;
    sf::Keyboard::Key KeyDonLeft = sf::Keyboard::Key::F;
    sf::Keyboard::Key KeyDonRight = sf::Keyboard::Key::J;
    sf::Keyboard::Key KeyKatRight = sf::Keyboard::Key::K;

    // Feature Toggles
    bool EnableStoryboard = true;
    bool EnableMenuStoryboard = true;
    bool EnableVideo = true;
    bool EnableNoteLimiter = false;
    int MaxNotesOnScreen = 50;
    int FpsLimit = 0; // 0 = Unlimited, 60, 120, 240
    std::string CurrentSkin = "Default";

    static sf::Color parseColor(const std::string& val) {
        std::vector<int> comps;
        std::stringstream ss(val);
        std::string part;
        while (std::getline(ss, part, ',')) {
            part = trimString(part);
            if (!part.empty()) {
                try {
                    comps.push_back(std::clamp(std::stoi(part), 0, 255));
                } catch (...) {}
            }
        }
        if (comps.size() >= 4) {
            return sf::Color(comps[0], comps[1], comps[2], comps[3]);
        }
        if (comps.size() == 3) {
            return sf::Color(comps[0], comps[1], comps[2], 255);
        }
        return sf::Color::White;
    }

public:
    ConfigFile() : binPath(get_executable_path()) {
        fs::path p1 = binPath / "config";
        fs::path p2 = binPath / "config.ini";

        if (fs::exists(p1)) {
            configPath = p1;
        } else if (fs::exists(p2)) {
            configPath = p2;
        } else {
            configPath = p1;
        }

        if (!fs::exists(configPath)) {
            saveConfig();
        } else {
            loadConfig();
            saveConfig();
        }
    }

    ~ConfigFile() {
        saveConfig();
    }

    bool loadConfig() {
        if (!fs::exists(configPath)) return false;

        std::ifstream file(configPath);
        if (!file.is_open()) return false;

        std::string line;
        while (std::getline(file, line)) {
            line = trimString(line);
            if (line.empty() || line[0] == '#' || line[0] == ';') continue;

            size_t colonPos = line.find(':');
            if (colonPos == std::string::npos) continue;

            std::string key = trimString(line.substr(0, colonPos));
            std::string val = trimString(line.substr(colonPos + 1));

            try {
                if (key == "HitSoundsVolume") {
                    HitSoundsVolume = std::clamp(std::stof(val), 0.0f, 1.0f);
                } else if (key == "MusicVolume") {
                    MusicVolume = std::clamp(std::stof(val), 0.0f, 1.0f);
                } else if (key == "KaColour") {
                    KaColour = parseColor(val);
                } else if (key == "DonColour") {
                    DonColour = parseColor(val);
                } else if (key == "SliderColour") {
                    SliderColour = parseColor(val);
                } else if (key == "SpinnerColour") {
                    SpinnerColour = parseColor(val);
                } else if (key == "KeyKatLeft") {
                    KeyKatLeft = stringToKey(val);
                } else if (key == "KeyDonLeft") {
                    KeyDonLeft = stringToKey(val);
                } else if (key == "KeyDonRight") {
                    KeyDonRight = stringToKey(val);
                } else if (key == "KeyKatRight") {
                    KeyKatRight = stringToKey(val);
                } else if (key == "EnableStoryboard") {
                    EnableStoryboard = (val == "1" || val == "true" || val == "True");
                } else if (key == "EnableMenuStoryboard") {
                    EnableMenuStoryboard = (val == "1" || val == "true" || val == "True");
                } else if (key == "EnableVideo") {
                    EnableVideo = (val == "1" || val == "true" || val == "True");
                } else if (key == "EnableNoteLimiter") {
                    EnableNoteLimiter = (val == "1" || val == "true" || val == "True");
                } else if (key == "MaxNotesOnScreen") {
                    MaxNotesOnScreen = std::clamp(std::stoi(val), 1, 20000);
                } else if (key == "FpsLimit") {
                    FpsLimit = std::max(0, std::stoi(val));
                } else if (key == "CurrentSkin" || key == "Skin") {
                    CurrentSkin = trimString(val);
                }
            } catch (...) {}
        }
        file.close();
        return true;
    }

    bool saveConfig() {
        std::ofstream file(configPath, std::ios::out | std::ios::trunc);
        if (!file.is_open()) return false;

        file << "HitSoundsVolume: " << HitSoundsVolume << "\n";
        file << "MusicVolume: " << MusicVolume << "\n";
        file << "KaColour: " << static_cast<int>(KaColour.r) << ", " << static_cast<int>(KaColour.g) << ", "
             << static_cast<int>(KaColour.b) << ", " << static_cast<int>(KaColour.a) << "\n";
        file << "DonColour: " << static_cast<int>(DonColour.r) << ", " << static_cast<int>(DonColour.g) << ", "
             << static_cast<int>(DonColour.b) << ", " << static_cast<int>(DonColour.a) << "\n";
        file << "SliderColour: " << static_cast<int>(SliderColour.r) << ", " << static_cast<int>(SliderColour.g) << ", "
             << static_cast<int>(SliderColour.b) << ", " << static_cast<int>(SliderColour.a) << "\n";
        file << "SpinnerColour: " << static_cast<int>(SpinnerColour.r) << ", " << static_cast<int>(SpinnerColour.g) << ", "
             << static_cast<int>(SpinnerColour.b) << ", " << static_cast<int>(SpinnerColour.a) << "\n";

        // Keybinds
        file << "KeyKatLeft: " << keyToString(KeyKatLeft) << "\n";
        file << "KeyDonLeft: " << keyToString(KeyDonLeft) << "\n";
        file << "KeyDonRight: " << keyToString(KeyDonRight) << "\n";
        file << "KeyKatRight: " << keyToString(KeyKatRight) << "\n";

        // Features
        file << "EnableStoryboard: " << (EnableStoryboard ? "1" : "0") << "\n";
        file << "EnableMenuStoryboard: " << (EnableMenuStoryboard ? "1" : "0") << "\n";
        file << "EnableVideo: " << (EnableVideo ? "1" : "0") << "\n";
        file << "EnableNoteLimiter: " << (EnableNoteLimiter ? "1" : "0") << "\n";
        file << "MaxNotesOnScreen: " << MaxNotesOnScreen << "\n";
        file << "FpsLimit: " << FpsLimit << "\n";
        file << "CurrentSkin: " << CurrentSkin << "\n";

        file.close();
        return true;
    }

    // Getters
    float getSoundsVol() const { return HitSoundsVolume; }
    float getMisucVol() const { return MusicVolume; }
    float getMusicVol() const { return MusicVolume; }
    sf::Color getKaColour() const { return KaColour; }
    sf::Color getDonColour() const { return DonColour; }
    sf::Color getSliderColour() const { return SliderColour; }
    sf::Color getSpinnerColour() const { return SpinnerColour; }

    sf::Keyboard::Key getKeyKatLeft() const { return KeyKatLeft; }
    sf::Keyboard::Key getKeyDonLeft() const { return KeyDonLeft; }
    sf::Keyboard::Key getKeyDonRight() const { return KeyDonRight; }
    sf::Keyboard::Key getKeyKatRight() const { return KeyKatRight; }

    bool isStoryboardEnabled() const { return EnableStoryboard; }
    bool isMenuStoryboardEnabled() const { return EnableMenuStoryboard; }
    bool isVideoEnabled() const { return EnableVideo; }
    bool isNoteLimiterEnabled() const { return EnableNoteLimiter; }
    int getMaxNotesOnScreen() const { return MaxNotesOnScreen; }
    int getFpsLimit() const { return FpsLimit; }
    std::string getCurrentSkin() const { return CurrentSkin; }

    // Setters
    void setSoundsVol(float v) { HitSoundsVolume = std::clamp(v, 0.0f, 1.0f); saveConfig(); }
    void setMisucVol(float v) { MusicVolume = std::clamp(v, 0.0f, 1.0f); saveConfig(); }
    void setMusicVol(float v) { MusicVolume = std::clamp(v, 0.0f, 1.0f); saveConfig(); }
    void setKaColour(const sf::Color& c) { KaColour = c; saveConfig(); }
    void setDonColour(const sf::Color& c) { DonColour = c; saveConfig(); }
    void setSliderColour(const sf::Color& c) { SliderColour = c; saveConfig(); }
    void setSpinnerColour(const sf::Color& c) { SpinnerColour = c; saveConfig(); }

    void setKeyKatLeft(sf::Keyboard::Key k) { KeyKatLeft = k; saveConfig(); }
    void setKeyDonLeft(sf::Keyboard::Key k) { KeyDonLeft = k; saveConfig(); }
    void setKeyDonRight(sf::Keyboard::Key k) { KeyDonRight = k; saveConfig(); }
    void setKeyKatRight(sf::Keyboard::Key k) { KeyKatRight = k; saveConfig(); }

    void setStoryboardEnabled(bool en) { EnableStoryboard = en; saveConfig(); }
    void setMenuStoryboardEnabled(bool en) { EnableMenuStoryboard = en; saveConfig(); }
    void setVideoEnabled(bool en) { EnableVideo = en; saveConfig(); }
    void setNoteLimiterEnabled(bool en) { EnableNoteLimiter = en; saveConfig(); }
    void setMaxNotesOnScreen(int n) { MaxNotesOnScreen = std::clamp(n, 1, 20000); saveConfig(); }
    void setFpsLimit(int limit) { FpsLimit = std::max(0, limit); saveConfig(); }
    void setCurrentSkin(const std::string& s) { CurrentSkin = s; saveConfig(); }
};
