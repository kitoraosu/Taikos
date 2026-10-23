#pragma once

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <memory>

class VideoPlayer {
public:
    VideoPlayer();
    ~VideoPlayer();

    bool load(const std::filesystem::path& videoPath, int videoOffsetMs = 0);
    void unload();

    void update(int audioPosMs);
    void draw(sf::RenderTarget& target, float dim = 0.90f);

    bool isLoaded() const;
    bool hasVideo() const;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

