#include <fstream>
#include <sstream>

#include "machine/machine.hpp"
#include "tui/tui.hpp"

int main(const int argc, char *argv[]) {
    Machine machine;

    std::ifstream file;
    std::istringstream empty;

    if (argc > 1) {
        file.open(argv[1]);

        if (!file || !machine.loadSection(file)) {
            std::cerr << "Failed to open file or load section\n";
            return EXIT_FAILURE;
        }
    }

    std::istream &input =
            argc > 1
                ? static_cast<std::istream &>(file)
                : static_cast<std::istream &>(empty);

    Tui(machine, input).run();

    return EXIT_SUCCESS;
}
