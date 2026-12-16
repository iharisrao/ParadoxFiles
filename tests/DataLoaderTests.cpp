#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include "TestHelpers.h"
#include "Tests.h"
#include "core/DataLoader.h"

namespace
{
    std::string testFolder()
    {
        std::error_code error;
        std::filesystem::path folder = std::filesystem::temp_directory_path(error);
        if (error) {
            folder = std::filesystem::current_path(error);
        }
        folder /= "paradox_loader_test";
        std::filesystem::create_directories(folder, error);
        return folder.string();
    }

    std::string writeFile(const std::string& folder, const std::string& name, const std::string& text)
    {
        std::string path = (std::filesystem::path(folder) / name).string();
        std::ofstream file(path, std::ios::binary);
        file << text;
        return path;
    }

    bool hasError(const LoadReport& report, const std::string& text)
    {
        return report.errors.find(text) != std::string::npos;
    }
}

void runDataLoaderTests()
{
    TestHelpers::section("DataLoader (text files)");

    std::string folder = testFolder();

    CaseList cases;
    std::string casesPath = writeFile(folder, "cases.txt",
        "\xEF\xBB\xBF" "C001|The Vanishing Heirloom|A necklace disappears.|Blackwood Mansion|9:30 PM|Easy|Open\r\n"
        "# caseId|title|summary|location|incidentTime|difficulty|status\n"
        "\n"
        "C002|The Last Broadcast|A radio host disappears.|City Radio|11:45 PM|Medium|\n"
        "C003|Too Few Fields|Easy\n"
        "C004||No title|Lab|1 PM|Easy|Open\n"
        "C001|Copy|Copy|Copy|Copy|Easy|Open\n");
    LoadReport report = DataLoader::loadCases(casesPath, cases);
    CaseRecord record;
    TestHelpers::check(report.loaded == 2 && cases.count() == 2, "two good case lines are loaded");
    TestHelpers::check(cases.searchCase("C001", record) && record.title == "The Vanishing Heirloom",
        "a UTF-8 BOM at the start of the file is removed");
    TestHelpers::check(cases.searchCase("C002", record) && record.status == "Open", "an empty status becomes Open");
    TestHelpers::check(report.skipped == 3, "three bad case lines are skipped, comments and blank lines are ignored");
    TestHelpers::check(hasError(report, "line 5: expected 7 fields"), "a line with the wrong number of fields is reported");
    TestHelpers::check(hasError(report, "line 6: missing case ID or title"), "a line without a title is reported");
    TestHelpers::check(hasError(report, "line 7: duplicate case ID C001"), "a duplicate case ID is reported");

    PersonList people;
    std::string peoplePath = writeFile(folder, "people.txt",
        "P001|C001|James Carter|Caretaker|Suspect|Keeps the keys.|I was in the kitchen.\n"
        "P002|C001|Emily Blackwood|Niece|Suspect|Argued with her uncle.|I was in the garden.\n"
        "P004|C001|Martha Quinn|Housekeeper|Witness|Works at the mansion.|I saw Emily.\n"
        "P001|C002|Victor Lane|Producer|Suspect|Runs the station.|I left early.\n"
        "P009|C009|Nobody|Ghost|Suspect|x|x\n"
        "P010|C001|Bad Type|Cook|Bystander|x|x\n"
        "P001|C001|Copy|Copy|Suspect|x|x\n"
        "P011|C001||Cook|Witness|x|x\n");
    report = DataLoader::loadPeople(peoplePath, cases, people);
    TestHelpers::check(report.loaded == 4 && people.count() == 4 && people.count("C001") == 3, "good people are loaded");
    TestHelpers::check(report.skipped == 4, "four bad people lines are skipped");
    TestHelpers::check(hasError(report, "unknown case C009"), "a person in a missing case is reported");
    TestHelpers::check(hasError(report, "type must be Suspect or Witness"), "a wrong person type is reported");
    TestHelpers::check(hasError(report, "duplicate person ID P001"), "a duplicate person ID is reported");
    TestHelpers::check(hasError(report, "missing person ID or name"), "a person without a name is reported");

    EvidenceList evidence;
    std::string evidencePath = writeFile(folder, "evidence.txt",
        "E001|C001|Broken Cabinet Lock|Physical|Opened with a key.|Study\n"
        "E002|C001|Muddy Footprints|Physical|From the garden.|Hallway\n"
        "E001|C002|Interrupted Recording|Digital|The show stops.|Studio\n"
        "E009|C009|Lost Item|Physical|x|x\n"
        "E001|C001|Copy|Physical|x|x\n");
    report = DataLoader::loadEvidence(evidencePath, cases, evidence);
    TestHelpers::check(report.loaded == 3 && evidence.count("C001") == 2, "good evidence is loaded");
    TestHelpers::check(report.skipped == 2 && hasError(report, "duplicate evidence ID E001")
        && hasError(report, "unknown case C009"), "bad evidence lines are skipped and reported");

    Solution solutions[2];
    int solutionCount = 0;
    std::string solutionsPath = writeFile(folder, "solutions.txt",
        "C001|P002|Emily took the spare key.\n"
        "C001|P001|Second answer for the same case.\n"
        "C002|P999|Unknown culprit.\n"
        "C009|P001|Unknown case.\n"
        "C002|P001|Victor never left.\n");
    report = DataLoader::loadSolutions(solutionsPath, cases, people, solutions, 2, solutionCount);
    TestHelpers::check(report.loaded == 2 && solutionCount == 2 && solutions[0].culpritId == "P002",
        "good solutions are loaded");
    TestHelpers::check(hasError(report, "duplicate solution for C001") && hasError(report, "unknown culprit P999")
        && hasError(report, "unknown case C009"), "bad solution lines are reported");

    Solution oneSlot[1];
    report = DataLoader::loadSolutions(solutionsPath, cases, people, oneSlot, 1, solutionCount);
    TestHelpers::check(solutionCount == 1 && hasError(report, "too many solutions"), "the solutions array never overflows");

    ClueGraph graph;
    graph.addVertex("C001", "P001", "James Carter", "Person");
    graph.addVertex("C001", "E001", "Broken Cabinet Lock", "Evidence");
    graph.addVertex("C001", "E002", "Muddy Footprints", "Evidence");
    std::string connectionsPath = writeFile(folder, "connections.txt",
        "C001|P001|E001\n"
        "C001|P001|E002\n"
        "C001|E001|P001\n"
        "C001|P001|E999\n"
        "C001|P001\n");
    report = DataLoader::loadConnections(connectionsPath, graph);
    TestHelpers::check(report.loaded == 2 && graph.edgeCount("C001") == 2, "good connections become graph edges");
    TestHelpers::check(report.skipped == 3 && hasError(report, "unknown ID or duplicate link")
        && hasError(report, "expected 3 fields"), "bad connection lines are reported");

    CaseList noCases;
    report = DataLoader::loadCases((std::filesystem::path(folder) / "missing.txt").string(), noCases);
    TestHelpers::check(report.loaded == 0 && noCases.isEmpty() && report.errors.find("Cannot open") == 0,
        "a missing file gives a clear error and loads nothing");

    std::error_code error;
    std::filesystem::remove_all(folder, error);
    TestHelpers::check(!error, "test files are cleaned up");
}
