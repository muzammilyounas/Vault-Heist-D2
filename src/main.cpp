// Vault Heist: The Escape Network - entry point (run it from the project folder: it reads assets/ and levels/)
#include <exception>
#include <iostream>
#include "gui/App.h"

int main() {
    try {
        App app;
        return app.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
}
