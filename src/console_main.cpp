#include <iostream>
#include <stdexcept>
#include <string>

void printBanner()
{
    std::cout << "==============================================\n";
    std::cout << "  PARADOX FILES - Console Mode\n";
    std::cout << "  Data Structures Lab (209112), IST\n";
    std::cout << "==============================================\n";
}

int readChoice()
{
    std::string line;
    if (!std::getline(std::cin, line)) {
        return 0;
    }

    while (!line.empty() && (line.back() == ' ' || line.back() == '\t')) {
        line.pop_back();
    }

    try {
        std::size_t used = 0;
        int value = std::stoi(line, &used);
        if (used != line.size()) {
            return -1;
        }
        return value;
    }
    catch (const std::exception&) {
        return -1;
    }
}

int main()
{
    printBanner();

    bool running = true;
    while (running) {
        std::cout << "\nMAIN MENU\n";
        std::cout << "  0. Exit\n";
        std::cout << "Choose: ";

        int choice = readChoice();
        switch (choice) {
        case 0:
            running = false;
            break;
        default:
            std::cout << "Invalid choice. Please enter a number from the menu.\n";
            break;
        }
    }

    std::cout << "Goodbye, detective.\n";
    return 0;
}
