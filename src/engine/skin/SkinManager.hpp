#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include "../filesystem/filesystem.hpp"

namespace fs = std::filesystem;

class SkinManager {
public:
    static std::vector<std::string> getAvailableSkins() {
        std::vector<std::string> skins;
        skins.push_back("Default");

        fs::path skinsDir = "Skins";
        if (fs::exists(skinsDir) && fs::is_directory(skinsDir)) {
            for (const auto& entry : fs::directory_iterator(skinsDir)) {
                if (entry.is_directory()) {
                    std::string name = pathToUtf8(entry.path().filename());
                    if (name != "Default") {
                        skins.push_back(name);
                    }
                }
            }
        }
        return skins;
    }

    static fs::path resolveTexture(const std::string& skinName, const std::string& assetName) {
        if (!skinName.empty() && skinName != "Default") {
            fs::path skinPath = fs::path("Skins") / skinName / assetName;
            if (fs::exists(skinPath)) return skinPath;
        }

        fs::path defSkin = fs::path("Skins") / "Default" / assetName;
        if (fs::exists(defSkin)) return defSkin;

        return resolve_asset_path(std::string("assets/") + assetName);
    }

    static fs::path resolveSound(const std::string& skinName, const std::string& soundName) {
        if (!skinName.empty() && skinName != "Default") {
            fs::path skinPath = fs::path("Skins") / skinName / soundName;
            if (fs::exists(skinPath)) return skinPath;
        }

        fs::path defSkin = fs::path("Skins") / "Default" / soundName;
        if (fs::exists(defSkin)) return defSkin;

        return resolve_asset_path(std::string("assets/") + soundName);
    }
};
