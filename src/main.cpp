// Vault Heist: The Living Vault - entry point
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
