// Vault Heist: The Living Vault - entry point
#include <exception>
#include <iostream>
#include "gui/App.h"

int main(int argc, char** argv) {
    try {
        App app;
        // dev-only: `VaultHeist --autoplay script.txt` plays a script of synthetic input in the real window (see gui/AutoPlayer.h)
        if (argc >= 3 && std::string(argv[1]) == "--autoplay" && !app.startAutoplay(argv[2])) { std::cerr << "cannot read " << argv[2] << "\n"; return 1; }
        if (argc >= 3 && std::string(argv[1]) == "--autoplay") app.lockWindowForDemo();
        return app.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
}
