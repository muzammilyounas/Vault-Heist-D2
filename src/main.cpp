// Vault Heist: The Escape Network - entry point (run it from the project folder: it reads assets/ and levels/)
#include <stdexcept>
#include <iostream>
#include "gui/App.h"

int main(int argc, char** argv) {
    try {
        App app;
#ifdef VH_DEV
        // dev-only: `VaultHeist --script file.txt` plays a script of synthetic input (see gui/DevScript.h)
        if (argc >= 3 && std::string(argv[1]) == "--script" && !app.devStart(argv[2])) { std::cerr << "cannot read " << argv[2] << "\n"; return 1; }
#else
        (void)argc; (void)argv;
#endif
        return app.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
}
