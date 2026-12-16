#include <iostream>
#include <stdexcept>
#include <string>
#include "console/ConsoleGame.h"
#include "TestHelpers.h"
#include "Tests.h"

struct TestEntry
{
    const char* name;
    void (*run)();
};

const int TEST_COUNT = 9;

const TestEntry TESTS[TEST_COUNT] = {
    { "PersonList (Singly Linked List)", runPersonListTests },
    { "EvidenceList (Doubly Linked List)", runEvidenceListTests },
    { "CaseList (Circular Linked List)", runCaseListTests },
    { "Stack and Queue", runStackQueueTests },
    { "EvidenceBST (Binary Search Tree)", runEvidenceBSTTests },
    { "CaseTree (General Tree)", runCaseTreeTests },
    { "ClueGraph (Graph)", runClueGraphTests },
    { "DataLoader (text files)", runDataLoaderTests },
    { "CaseManager (whole system)", runCaseManagerTests }
};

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

    while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r')) {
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

std::string dataFolder(const char* programPath)
{
    std::string path = programPath == nullptr ? "" : programPath;
    std::size_t slash = path.find_last_of("/\\");
    if (slash == std::string::npos) {
        return "data";
    }
    return path.substr(0, slash + 1) + "data";
}

void runOneTest(int index)
{
    TestHelpers::reset();
    TESTS[index].run();
    TestHelpers::summary();
}

void runAllTests()
{
    TestHelpers::reset();
    for (int i = 0; i < TEST_COUNT; i++) {
        TESTS[i].run();
    }
    TestHelpers::summary();
}

void testsMenu()
{
    bool running = true;
    while (running) {
        std::cout << "\nTESTS\n";
        for (int i = 0; i < TEST_COUNT; i++) {
            std::cout << "  " << i + 1 << ". " << TESTS[i].name << "\n";
        }
        std::cout << "  " << TEST_COUNT + 1 << ". Run all tests\n";
        std::cout << "  0. Back\n";
        std::cout << "Choose: ";

        int choice = readChoice();
        if (choice == 0) {
            running = false;
        }
        else if (choice >= 1 && choice <= TEST_COUNT) {
            runOneTest(choice - 1);
        }
        else if (choice == TEST_COUNT + 1) {
            runAllTests();
        }
        else {
            std::cout << "Invalid choice. Please enter a number from the menu.\n";
        }
    }
}

int main(int argc, char* argv[])
{
    printBanner();
    std::string folder = dataFolder(argc > 0 ? argv[0] : nullptr);

    bool running = true;
    while (running) {
        std::cout << "\nMAIN MENU\n";
        std::cout << "  1. Start investigation\n";
        std::cout << "  2. Run data structure tests\n";
        std::cout << "  0. Exit\n";
        std::cout << "Choose: ";

        int choice = readChoice();
        switch (choice) {
        case 1: {
            ConsoleGame game;
            game.run(folder);
            break;
        }
        case 2:
            testsMenu();
            break;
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