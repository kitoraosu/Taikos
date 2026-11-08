#include "app/GameApp.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        GameApp app;
        if (argc > 1 && (std::string(argv[1]) == "--screenshot" || std::string(argv[1]) == "--screenshots")) {
            app.runScreenshots();
            return 0;
        }
        app.run();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
