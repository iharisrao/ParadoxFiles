#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include "TestHelpers.h"
#include "Tests.h"
#include "core/CaseManager.h"

namespace
{
    Person makePerson(const std::string& personId, const std::string& name, const std::string& type)
    {
        Person person;
        person.personId = personId;
        person.name = name;
        person.role = "Staff";
        person.type = type;
        person.statement = "Statement of " + name;
        return person;
    }

    Evidence makeEvidence(const std::string& evidenceId, const std::string& title, const std::string& category)
    {
        Evidence item;
        item.evidenceId = evidenceId;
        item.title = title;
        item.category = category;
        return item;
    }

    CaseRecord makeCase(const std::string& caseId, const std::string& title)
    {
        CaseRecord record;
        record.caseId = caseId;
        record.title = title;
        return record;
    }

    void writeFile(const std::filesystem::path& path, const std::string& text)
    {
        std::ofstream file(path.string(), std::ios::binary);
        file << text;
    }

    std::string parentOf(const CaseManager& manager, const std::string& id)
    {
        TreeNodeInfo info;
        if (!manager.caseFileTree().getInfo(id, info)) {
            return "";
        }
        return info.parentLabel;
    }
}

void runCaseManagerTests()
{
    TestHelpers::section("CaseManager (whole system)");

    CaseManager manager;
    Result result;

    TestHelpers::check(manager.addCase(makeCase("C001", "The Vanishing Heirloom")).success
        && manager.addCase(makeCase("C002", "The Last Broadcast")).success, "add two cases");
    TestHelpers::check(manager.addCase(makeCase("C001", "Copy")).message == "This case ID already exists.",
        "a duplicate case ID is rejected");
    TestHelpers::check(manager.addCase(makeCase("", "No ID")).message == "Please enter a case ID.",
        "a case needs an ID");
    TestHelpers::check(manager.addCase(makeCase("C-9", "Bad ID")).message == "IDs can only use letters and numbers.",
        "IDs can only use letters and numbers");
    TestHelpers::check(manager.addPerson(makePerson("P001", "James Carter", "Suspect")).message == "Open a case first.",
        "records cannot be added before a case is open");

    TestHelpers::check(manager.openCase("C001").success && manager.openCaseId() == "C001", "open a case");
    TestHelpers::check(!manager.openCase("C999").success, "opening a missing case fails");
    TestHelpers::check(manager.caseFileTree().count() == 5, "opening a case builds its case file tree");

    manager.addPerson(makePerson("P001", "James Carter", "Suspect"));
    manager.addPerson(makePerson("P002", "Emily Blackwood", "Suspect"));
    manager.addPerson(makePerson("P004", "Martha Quinn", "Witness"));
    manager.addPerson(makePerson("P005", "Oscar Bell", "Witness"));
    manager.addEvidence(makeEvidence("E001", "Broken Cabinet Lock", "Physical"));
    manager.addEvidence(makeEvidence("E002", "Muddy Footprints", "Physical"));
    manager.addEvidence(makeEvidence("E003", "Spare Key Record", "Document"));
    TestHelpers::check(manager.people().count("C001") == 4 && manager.evidence().count("C001") == 3,
        "people go into the singly list and evidence into the doubly list");
    TestHelpers::check(manager.evidenceIndex().count() == 3 && manager.caseFileTree().count() == 14
        && manager.board().vertexCount("C001") == 7, "the BST, tree and graph stay in sync with the lists");
    TestHelpers::check(manager.addPerson(makePerson("E001", "Clash", "Suspect")).message == "This ID already exists in this case.",
        "a person cannot use an evidence ID of the same case");
    TestHelpers::check(manager.addPerson(makePerson("P009", "Nobody", "Bystander")).message == "Type must be Suspect or Witness.",
        "a person needs a valid type");

    TestHelpers::check(manager.addLink("P001", "E001").success && manager.addLink("P001", "E003").success
        && manager.addLink("P002", "E002").success && manager.addLink("P004", "P005").success, "link items on the board");
    TestHelpers::check(manager.addLink("E001", "P001").message == "These items are already linked.", "a duplicate link is rejected");
    TestHelpers::check(manager.addLink("P001", "P001").message == "An item cannot be linked to itself.", "a self link is rejected");
    TestHelpers::check(manager.addLink("P001", "E999").message == "Person or evidence not found.", "a link to a missing item is rejected");

    VertexInfo info;
    TestHelpers::check(manager.mostConnected(info).success && info.id == "P001" && info.degree == 2,
        "most connected item");
    std::string order;
    TestHelpers::check(manager.exploreBoard("P001", false, order).success
        && order == "James Carter, Broken Cabinet Lock, Spare Key Record", "BFS on the board");
    std::string path;
    TestHelpers::check(manager.findConnection("P001", "P002", path).message == "James Carter and Emily Blackwood are not connected.",
        "two items without a chain are not connected");
    manager.addLink("P001", "E002");
    TestHelpers::check(manager.findConnection("P001", "P002", path).success
        && path == "James Carter -> Muddy Footprints -> Emily Blackwood", "connection chain between two people");

    TestHelpers::check(manager.deleteEvidence("E001").success && !manager.board().hasVertex("C001", "E001")
        && !manager.caseFileTree().contains("E001") && manager.evidenceIndex().count() == 2,
        "delete evidence from the list, BST, tree and graph");
    result = manager.undo();
    Evidence item;
    TestHelpers::check(result.message == "E001 restored to position 1." && manager.evidence().getAt("C001", 0, item)
        && item.evidenceId == "E001", "undo puts deleted evidence back at its old position");
    TestHelpers::check(manager.board().hasEdge("C001", "P001", "E001") && manager.caseFileTree().contains("E001")
        && manager.evidenceIndex().count() == 3, "undo also restores its board link, tree node and BST node");

    TestHelpers::check(manager.updatePerson("P002", makePerson("P002", "Emily B.", "Witness")).success
        && parentOf(manager, "P002") == "Witnesses", "changing the type moves the person in the tree");
    TestHelpers::check(manager.undo().message == "P002 changes undone." && parentOf(manager, "P002") == "Suspects",
        "undo moves the person back");

    TestHelpers::check(manager.lastActionLabel() == "Linked P001 and E002", "the undo stack shows the newest action on top");
    TestHelpers::check(manager.undo().success && !manager.board().hasEdge("C001", "P001", "E002"), "undo a new link");
    TestHelpers::check(manager.removeLink("P004", "P005").success && manager.undo().success
        && manager.board().hasEdge("C001", "P004", "P005"), "undo a removed link");

    TestHelpers::check(manager.requestInterview("P004").success && manager.requestInterview("P005").success,
        "queue two witnesses");
    TestHelpers::check(manager.requestInterview("P001").message == "Only witnesses can be interviewed.",
        "a suspect cannot be queued");
    TestHelpers::check(manager.requestInterview("P004").message == "This witness is already in the queue.",
        "a witness cannot be queued twice");
    TestHelpers::check(manager.deletePerson("P004").message == "This witness is waiting for an interview.",
        "a queued witness cannot be deleted");
    Person witness;
    TestHelpers::check(manager.interviewNext(witness).success && witness.personId == "P004" && witness.interviewed,
        "the first queued witness is interviewed first");
    TestHelpers::check(manager.interviewNext(witness).success && witness.personId == "P005", "then the second witness");
    TestHelpers::check(manager.interviewNext(witness).message == "There are no witnesses waiting for an interview.",
        "interview next on an empty queue");
    TestHelpers::check(manager.requestInterview("P004").message == "This witness has already been interviewed.",
        "an interviewed witness cannot be queued again");

    TestHelpers::check(manager.openCase("C002").success && !manager.canUndo() && manager.interviewQueue().isEmpty(),
        "opening another case clears the undo stack and the queue");
    TestHelpers::check(manager.people().count("C002") == 0 && manager.evidenceIndex().count() == 0,
        "each case only sees its own records");

    Solution solution;
    solution.caseId = "C001";
    solution.culpritId = "P002";
    solution.explanation = "Emily took the spare key.";
    TestHelpers::check(manager.addSolution(solution), "add the hidden solution");
    manager.openCase("C001");
    bool correct = true;
    Solution revealed;
    TestHelpers::check(manager.submitConclusion("P004", correct, revealed).message == "Please choose a suspect.",
        "only a suspect can be accused");
    result = manager.submitConclusion("P001", correct, revealed);
    CaseRecord record;
    TestHelpers::check(result.message == "NOT PROVEN" && !correct && revealed.explanation == "Emily took the spare key."
        && manager.cases().searchCase("C001", record) && record.status == "Not Proven",
        "a wrong accusation marks the case Not Proven and shows the solution");
    TestHelpers::check(!manager.hasOpenCase(), "submitting a conclusion closes the case");
    manager.openCase("C001");
    TestHelpers::check(manager.submitConclusion("P002", correct, revealed).message == "CASE SOLVED" && correct,
        "the right accusation solves the case");

    TestHelpers::check(manager.deleteCase("C001").success && manager.people().count("C001") == 0
        && manager.evidence().count("C001") == 0 && manager.board().vertexCount("C001") == 0,
        "deleting a case deletes its people, evidence and board items");

    std::error_code error;
    std::filesystem::path folder = std::filesystem::temp_directory_path(error);
    if (error) {
        folder = std::filesystem::current_path(error);
    }
    folder /= "paradox_manager_test";
    std::filesystem::create_directories(folder, error);
    writeFile(folder / "cases.txt", "C001|The Vanishing Heirloom|Summary|Mansion|9:30 PM|Easy|Open\n");
    writeFile(folder / "people.txt",
        "P001|C001|James Carter|Caretaker|Suspect|x|x\n"
        "P004|C001|Martha Quinn|Housekeeper|Witness|x|x\n");
    writeFile(folder / "evidence.txt", "E001|C001|Broken Cabinet Lock|Physical|x|Study\n");
    writeFile(folder / "solutions.txt", "C001|P001|James did it.\n");
    writeFile(folder / "connections.txt", "C001|P001|E001\nC001|P004|E001\n");

    CaseManager loaded;
    LoadReport report = loaded.loadData(folder.string());
    TestHelpers::check(report.loaded == 7 && report.errors.empty(), "loadData reads all five data files");
    TestHelpers::check(loaded.openCase("C001").success && loaded.caseFileTree().count() == 9
        && loaded.board().edgeCount("C001") == 2, "loaded data fills the tree and the board");

    CaseManager missing;
    report = missing.loadData((folder / "nothing").string());
    TestHelpers::check(report.loaded == 0 && report.errors.find("Cannot open") == 0, "loadData reports a missing folder");

    std::filesystem::remove_all(folder, error);
}