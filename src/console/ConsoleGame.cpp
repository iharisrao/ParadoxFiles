#include "console/ConsoleGame.h"
#include "core/TextUtils.h"

#include <iostream>

ConsoleGame::ConsoleGame()
{
}

std::string ConsoleGame::readLine(const std::string& prompt)
{
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return "";
    }
    return TextUtils::trim(line);
}

std::string ConsoleGame::readField(const std::string& label, const std::string& current)
{
    std::string value = readLine(label + " [" + current + "]: ");
    return value.empty() ? current : value;
}

int ConsoleGame::readChoice()
{
    std::cout << "Choose: ";
    std::string line;
    if (!std::getline(std::cin, line)) {
        return 0;
    }

    line = TextUtils::trim(line);
    if (line.empty()) {
        return -1;
    }
    if (line.size() > 3) {
        return -1;
    }
    for (char digit : line) {
        if (digit < '0' || digit > '9') {
            return -1;
        }
    }
    return std::stoi(line);
}

bool ConsoleGame::confirm(const std::string& question)
{
    std::string answer = readLine(question + " (y/n): ");
    return answer == "y" || answer == "Y" || answer == "yes" || answer == "Yes";
}

std::string ConsoleGame::readType(const std::string& current)
{
    std::string prompt = "Type (S = Suspect, W = Witness)";
    std::string answer = current.empty() ? readLine(prompt + ": ") : readField(prompt, current);

    if (answer == "S" || answer == "s") {
        return "Suspect";
    }
    if (answer == "W" || answer == "w") {
        return "Witness";
    }
    return answer;
}

void ConsoleGame::printTitle(const std::string& title)
{
    std::cout << "\n----------------------------------------------\n";
    std::cout << "  " << title << "\n";
    std::cout << "----------------------------------------------\n";
}

void ConsoleGame::showResult(const Result& result)
{
    std::cout << (result.success ? "  [OK] " : "  [!] ") << result.message << "\n";
}

void ConsoleGame::showPerson(const Person& person)
{
    std::cout << "  ID:          " << person.personId << "\n";
    std::cout << "  Name:        " << person.name << "\n";
    std::cout << "  Role:        " << person.role << "\n";
    std::cout << "  Type:        " << person.type << "\n";
    std::cout << "  Description: " << person.description << "\n";
    if (person.type == "Witness") {
        std::cout << "  Interviewed: " << (person.interviewed ? "Yes" : "No") << "\n";
    }
}

void ConsoleGame::showEvidence(const Evidence& item)
{
    std::cout << "  ID:          " << item.evidenceId << "\n";
    std::cout << "  Title:       " << item.title << "\n";
    std::cout << "  Category:    " << item.category << "\n";
    std::cout << "  Description: " << item.description << "\n";
    std::cout << "  Found at:    " << item.foundAt << "\n";
}

void ConsoleGame::run(const std::string& dataFolder)
{
    LoadReport report = manager.loadData(dataFolder);
    std::cout << "\nLoaded " << report.loaded << " records from " << dataFolder << ".\n";
    if (!report.errors.empty()) {
        std::cout << "Some lines could not be loaded:\n" << report.errors;
    }
    caseArchives();
}

void ConsoleGame::caseArchives()
{
    while (true) {
        printTitle("CASE ARCHIVES (Circular Linked List)");
        manager.cases().displayCases(std::cout);
        std::cout << "\n  1. Next case\n";
        std::cout << "  2. Open selected case\n";
        std::cout << "  3. Open case by ID\n";
        std::cout << "  4. Add case\n";
        std::cout << "  5. Update case\n";
        std::cout << "  6. Delete case\n";
        std::cout << "  7. Show list nodes\n";
        std::cout << "  0. Back\n";

        CaseRecord record;
        switch (readChoice()) {
        case 1:
            if (!manager.nextCase()) {
                std::cout << "  [!] There are no cases.\n";
            }
            break;
        case 2:
            if (manager.cases().current(record)) {
                openCase(record.caseId);
            }
            else {
                std::cout << "  [!] There are no cases.\n";
            }
            break;
        case 3:
            openCase(readLine("Case ID: "));
            break;
        case 4:
            addCase();
            break;
        case 5:
            updateCase();
            break;
        case 6:
            deleteCase();
            break;
        case 7:
            manager.cases().displayChain(std::cout);
            break;
        case 0:
            return;
        default:
            std::cout << "  [!] Invalid choice. Please enter a number from the menu.\n";
            break;
        }
    }
}

void ConsoleGame::addCase()
{
    CaseRecord record;
    record.caseId = readLine("Case ID: ");
    record.title = readLine("Title: ");
    record.summary = readLine("Summary: ");
    record.location = readLine("Location: ");
    record.incidentTime = readLine("Incident time: ");
    record.difficulty = readLine("Difficulty (Easy/Medium/Hard): ");
    showResult(manager.addCase(record));
}

void ConsoleGame::updateCase()
{
    std::string caseId = readLine("Case ID to update: ");
    CaseRecord record;
    if (!manager.cases().searchCase(caseId, record)) {
        std::cout << "  [!] Case not found.\n";
        return;
    }

    std::cout << "Press Enter to keep the value in brackets.\n";
    record.title = readField("Title", record.title);
    record.summary = readField("Summary", record.summary);
    record.location = readField("Location", record.location);
    record.incidentTime = readField("Incident time", record.incidentTime);
    record.difficulty = readField("Difficulty", record.difficulty);
    showResult(manager.updateCase(caseId, record));
}

void ConsoleGame::deleteCase()
{
    std::string caseId = readLine("Case ID to delete: ");
    if (!manager.cases().exists(caseId)) {
        std::cout << "  [!] Case not found.\n";
        return;
    }
    if (!confirm("Delete " + caseId + " with all its people, evidence and links? This cannot be undone.")) {
        std::cout << "  Delete cancelled.\n";
        return;
    }
    showResult(manager.deleteCase(caseId));
}

void ConsoleGame::openCase(const std::string& caseId)
{
    Result result = manager.openCase(caseId);
    showResult(result);
    if (!result.success) {
        return;
    }
    showIntroduction();
    investigationRoom();
}

void ConsoleGame::showIntroduction() const
{
    CaseRecord record;
    if (!manager.cases().searchCase(manager.openCaseId(), record)) {
        return;
    }

    printTitle("CASE " + record.caseId + ": " + record.title);
    std::cout << "  Location:   " << record.location << "\n";
    std::cout << "  Time:       " << record.incidentTime << "\n";
    std::cout << "  Difficulty: " << record.difficulty << "\n";
    std::cout << "  Status:     " << record.status << "\n\n";
    std::cout << "  " << record.summary << "\n\n";
    std::cout << "People involved:\n";
    manager.people().displayPeople(record.caseId, std::cout);
}

void ConsoleGame::investigationRoom()
{
    while (manager.hasOpenCase()) {
        CaseRecord record;
        manager.cases().searchCase(manager.openCaseId(), record);
        printTitle("INVESTIGATION ROOM - " + record.caseId + " " + record.title);
        std::cout << "  1. People records (Singly Linked List)\n";
        std::cout << "  2. Evidence records (Doubly Linked List + BST)\n";
        std::cout << "  3. Witness interviews (Queue)\n";
        std::cout << "  4. Case file tree (General Tree + BST)\n";
        std::cout << "  5. Investigation board (Graph)\n";
        std::cout << "  6. Undo last action (Stack)";
        if (manager.canUndo()) {
            std::cout << " - " << manager.lastActionLabel();
        }
        std::cout << "\n";
        std::cout << "  7. Final conclusion\n";
        std::cout << "  0. Back to case archives\n";

        switch (readChoice()) {
        case 1:
            peopleMenu();
            break;
        case 2:
            evidenceMenu();
            break;
        case 3:
            interviewMenu();
            break;
        case 4:
            caseFileMenu();
            break;
        case 5:
            boardMenu();
            break;
        case 6:
            undoLastAction();
            break;
        case 7:
            if (finalConclusion()) {
                return;
            }
            break;
        case 0:
            return;
        default:
            std::cout << "  [!] Invalid choice. Please enter a number from the menu.\n";
            break;
        }
    }
}

void ConsoleGame::peopleMenu()
{
    while (true) {
        printTitle("PEOPLE RECORDS (Singly Linked List)");
        manager.people().displayPeople(manager.openCaseId(), std::cout);
        std::cout << "\n  1. Add person\n";
        std::cout << "  2. Search person\n";
        std::cout << "  3. Update person\n";
        std::cout << "  4. Delete person\n";
        std::cout << "  5. Show list nodes\n";
        std::cout << "  0. Back\n";

        switch (readChoice()) {
        case 1:
            addPerson();
            break;
        case 2:
            searchPerson();
            break;
        case 3:
            updatePerson();
            break;
        case 4:
            deletePerson();
            break;
        case 5:
            manager.people().displayChain(std::cout);
            std::cout << "\n";
            break;
        case 0:
            return;
        default:
            std::cout << "  [!] Invalid choice. Please enter a number from the menu.\n";
            break;
        }
    }
}

void ConsoleGame::addPerson()
{
    Person person;
    person.personId = readLine("Person ID: ");
    person.name = readLine("Name: ");
    person.role = readLine("Role: ");
    person.type = readType("");
    person.description = readLine("Description: ");
    person.statement = readLine("Statement: ");
    showResult(manager.addPerson(person));
}

void ConsoleGame::searchPerson() const
{
    std::string personId = readLine("Person ID: ");
    Person person;
    if (!manager.people().searchPerson(manager.openCaseId(), personId, person)) {
        std::cout << "  [!] Person not found.\n";
        return;
    }
    showPerson(person);
}

void ConsoleGame::updatePerson()
{
    std::string personId = readLine("Person ID to update: ");
    Person person;
    if (!manager.people().searchPerson(manager.openCaseId(), personId, person)) {
        std::cout << "  [!] Person not found.\n";
        return;
    }

    std::cout << "Press Enter to keep the value in brackets.\n";
    person.name = readField("Name", person.name);
    person.role = readField("Role", person.role);
    person.type = readType(person.type);
    person.description = readField("Description", person.description);
    person.statement = readField("Statement", person.statement);
    showResult(manager.updatePerson(personId, person));
}

void ConsoleGame::deletePerson()
{
    showResult(manager.deletePerson(readLine("Person ID to delete: ")));
}

void ConsoleGame::evidenceMenu()
{
    while (true) {
        std::string caseId = manager.openCaseId();
        if (manager.evidence().cursorIndex(caseId) < 0) {
            manager.firstEvidence();
        }

        printTitle("EVIDENCE RECORDS (Doubly Linked List + BST)");
        manager.evidence().displayForward(caseId, std::cout);
        showCurrentEvidence();
        std::cout << "\n  1. Next\n";
        std::cout << "  2. Previous\n";
        std::cout << "  3. Show list backward\n";
        std::cout << "  4. Add evidence\n";
        std::cout << "  5. Search by ID\n";
        std::cout << "  6. Search by title (BST)\n";
        std::cout << "  7. Update evidence\n";
        std::cout << "  8. Delete evidence\n";
        std::cout << "  9. Sort A-Z (BST in-order)\n";
        std::cout << "  10. Show list nodes\n";
        std::cout << "  0. Back\n";

        switch (readChoice()) {
        case 1:
            if (manager.evidence().count(caseId) == 0) {
                std::cout << "  [!] No evidence in this case.\n";
            }
            else if (!manager.nextEvidence()) {
                std::cout << "  [!] This is the last evidence item.\n";
            }
            break;
        case 2:
            if (manager.evidence().count(caseId) == 0) {
                std::cout << "  [!] No evidence in this case.\n";
            }
            else if (!manager.previousEvidence()) {
                std::cout << "  [!] This is the first evidence item.\n";
            }
            break;
        case 3:
            manager.evidence().displayBackward(caseId, std::cout);
            break;
        case 4:
            addEvidence();
            break;
        case 5:
            searchEvidenceById();
            break;
        case 6:
            searchEvidenceByTitle();
            break;
        case 7:
            updateEvidence();
            break;
        case 8:
            deleteEvidence();
            break;
        case 9:
            showSortedEvidence();
            break;
        case 10:
            manager.evidence().displayChain(std::cout);
            break;
        case 0:
            return;
        default:
            std::cout << "  [!] Invalid choice. Please enter a number from the menu.\n";
            break;
        }
    }
}

void ConsoleGame::showCurrentEvidence() const
{
    std::string caseId = manager.openCaseId();
    int position = manager.evidence().cursorIndex(caseId);
    Evidence item;
    if (position < 0 || !manager.evidence().current(item)) {
        return;
    }

    std::cout << "\nCurrent (" << position + 1 << " of " << manager.evidence().count(caseId) << "):\n";
    showEvidence(item);
}

void ConsoleGame::addEvidence()
{
    Evidence item;
    item.evidenceId = readLine("Evidence ID: ");
    item.title = readLine("Title: ");
    item.category = readLine("Category (Physical/Document/Digital/Testimony): ");
    item.description = readLine("Description: ");
    item.foundAt = readLine("Found at: ");
    showResult(manager.addEvidence(item));
}

void ConsoleGame::searchEvidenceById() const
{
    std::string evidenceId = readLine("Evidence ID: ");
    Evidence item;
    if (!manager.evidence().searchEvidence(manager.openCaseId(), evidenceId, item)) {
        std::cout << "  [!] Evidence not found.\n";
        return;
    }
    showEvidence(item);
}

void ConsoleGame::searchEvidenceByTitle() const
{
    std::string title = readLine("Title: ");
    Evidence item;
    if (!manager.findEvidenceByTitle(title, item)) {
        std::cout << "  [!] No evidence with this title.\n";
        return;
    }
    showEvidence(item);
}

void ConsoleGame::updateEvidence()
{
    std::string evidenceId = readLine("Evidence ID to update: ");
    Evidence item;
    if (!manager.evidence().searchEvidence(manager.openCaseId(), evidenceId, item)) {
        std::cout << "  [!] Evidence not found.\n";
        return;
    }

    std::cout << "Press Enter to keep the value in brackets.\n";
    item.title = readField("Title", item.title);
    item.category = readField("Category", item.category);
    item.description = readField("Description", item.description);
    item.foundAt = readField("Found at", item.foundAt);
    showResult(manager.updateEvidence(evidenceId, item));
}

void ConsoleGame::deleteEvidence()
{
    showResult(manager.deleteEvidence(readLine("Evidence ID to delete: ")));
}

void ConsoleGame::showSortedEvidence() const
{
    const EvidenceBST& bst = manager.evidenceIndex();
    if (bst.isEmpty()) {
        std::cout << "  [!] No evidence in this case.\n";
        return;
    }

    std::cout << "Evidence A-Z:\n";
    for (int i = 0; i < bst.count(); i++) {
        std::string title;
        std::string evidenceId;
        if (bst.inorderAt(i, title, evidenceId)) {
            std::cout << "  " << i + 1 << ". " << title << " (" << evidenceId << ")\n";
        }
    }
}

void ConsoleGame::interviewMenu()
{
    while (true) {
        printTitle("WITNESS INTERVIEWS (Queue - first in, first out)");
        showWitnesses();
        showQueue();
        std::cout << "\n  1. Add witness to the queue\n";
        std::cout << "  2. Interview next witness\n";
        std::cout << "  0. Back\n";

        switch (readChoice()) {
        case 1:
            showResult(manager.requestInterview(readLine("Witness ID: ")));
            break;
        case 2:
            interviewNext();
            break;
        case 0:
            return;
        default:
            std::cout << "  [!] Invalid choice. Please enter a number from the menu.\n";
            break;
        }
    }
}

void ConsoleGame::showWitnesses() const
{
    std::string caseId = manager.openCaseId();
    int shown = 0;
    for (int i = 0; i < manager.people().count(caseId); i++) {
        Person person;
        if (!manager.people().getAt(caseId, i, person) || person.type != "Witness") {
            continue;
        }

        std::string status = "not in queue";
        if (person.interviewed) {
            status = "interviewed";
        }
        else if (manager.interviewQueue().contains(person.personId)) {
            status = "waiting";
        }
        std::cout << person.personId << " | " << person.name << " | " << person.role << " | " << status << "\n";
        shown++;
    }
    if (shown == 0) {
        std::cout << "No witnesses in this case.\n";
    }
}

void ConsoleGame::showQueue() const
{
    const Queue<std::string>& waiting = manager.interviewQueue();
    if (waiting.isEmpty()) {
        std::cout << "\nQueue: empty\n";
        return;
    }

    std::cout << "\nQueue (front -> rear): ";
    for (int i = 0; i < waiting.size(); i++) {
        std::string personId;
        Person person;
        if (waiting.getAt(i, personId)) {
            if (i > 0) {
                std::cout << " -> ";
            }
            bool found = manager.people().searchPerson(manager.openCaseId(), personId, person);
            std::cout << (found ? person.name : personId);
        }
    }
    std::cout << "\n";
}

void ConsoleGame::interviewNext()
{
    Person witness;
    Result result = manager.interviewNext(witness);
    showResult(result);
    if (!result.success) {
        return;
    }
    std::cout << "\n  " << witness.name << " (" << witness.role << ") says:\n";
    std::cout << "  \"" << witness.statement << "\"\n";
}

void ConsoleGame::caseFileMenu() const
{
    while (true) {
        const CaseTree& tree = manager.caseFileTree();
        const EvidenceBST& bst = manager.evidenceIndex();

        printTitle("CASE FILE TREE (General Tree + BST)");
        std::cout << "  General tree: " << tree.count() << " nodes, height " << tree.height() << "\n";
        std::cout << "  Evidence BST: " << bst.count() << " nodes, height " << bst.height() << "\n\n";
        std::cout << "  1. Show case file tree\n";
        std::cout << "  2. Pre-order traversal\n";
        std::cout << "  3. Post-order traversal\n";
        std::cout << "  4. Level-order traversal\n";
        std::cout << "  5. Find a node (parent, children, level, path)\n";
        std::cout << "  6. Show evidence BST\n";
        std::cout << "  7. BST in-order traversal\n";
        std::cout << "  8. BST pre-order traversal\n";
        std::cout << "  9. BST post-order traversal\n";
        std::cout << "  0. Back\n";

        switch (readChoice()) {
        case 1:
            tree.displayTree(std::cout);
            break;
        case 2:
            std::cout << "Pre-order: " << tree.preorder() << "\n";
            break;
        case 3:
            std::cout << "Post-order: " << tree.postorder() << "\n";
            break;
        case 4:
            std::cout << "Level-order: " << tree.levelOrder() << "\n";
            break;
        case 5:
            showTreeNode();
            break;
        case 6:
            std::cout << "(right side is at the top, left side at the bottom)\n";
            bst.displayTree(std::cout);
            break;
        case 7:
            std::cout << "In-order: " << bst.inorder() << "\n";
            break;
        case 8:
            std::cout << "Pre-order: " << bst.preorder() << "\n";
            break;
        case 9:
            std::cout << "Post-order: " << bst.postorder() << "\n";
            break;
        case 0:
            return;
        default:
            std::cout << "  [!] Invalid choice. Please enter a number from the menu.\n";
            break;
        }
    }
}

void ConsoleGame::showTreeNode() const
{
    std::string id = readLine("Record ID (for example P001 or E001): ");
    TreeNodeInfo info;
    if (!manager.caseFileTree().getInfo(id, info)) {
        std::cout << "  [!] This ID is not in the case file tree.\n";
        return;
    }

    std::cout << "  Node:     " << info.label << "\n";
    std::cout << "  Parent:   " << (info.parentLabel.empty() ? "(root)" : info.parentLabel) << "\n";
    std::cout << "  Children: " << info.childCount << "\n";
    std::cout << "  Level:    " << info.level << "\n";
    std::cout << "  Path:     " << info.path << "\n";
}

void ConsoleGame::boardMenu()
{
    while (true) {
        printTitle("INVESTIGATION BOARD (Undirected Graph, adjacency list)");
        showBoard();
        std::cout << "\n  1. Show adjacency list\n";
        std::cout << "  2. Link two items\n";
        std::cout << "  3. Remove a link\n";
        std::cout << "  4. Explore with BFS (Queue)\n";
        std::cout << "  5. Explore with DFS (Stack)\n";
        std::cout << "  6. Connection path between two items\n";
        std::cout << "  7. Most connected item\n";
        std::cout << "  0. Back\n";

        switch (readChoice()) {
        case 1:
            manager.board().display(manager.openCaseId(), std::cout);
            break;
        case 2:
            linkItems();
            break;
        case 3:
            unlinkItems();
            break;
        case 4:
            exploreBoard(false);
            break;
        case 5:
            exploreBoard(true);
            break;
        case 6:
            showConnection();
            break;
        case 7:
            showMostConnected();
            break;
        case 0:
            return;
        default:
            std::cout << "  [!] Invalid choice. Please enter a number from the menu.\n";
            break;
        }
    }
}

void ConsoleGame::showBoard() const
{
    const ClueGraph& board = manager.board();
    std::string caseId = manager.openCaseId();

    std::cout << "  Vertices: " << board.vertexCount(caseId) << ", edges: " << board.edgeCount(caseId) << "\n\n";
    for (int i = 0; i < board.vertexCount(caseId); i++) {
        VertexInfo info;
        if (board.vertexAt(caseId, i, info)) {
            std::cout << info.id << " | " << info.label << " | " << info.type << " | degree " << info.degree << "\n";
        }
    }
}

void ConsoleGame::linkItems()
{
    std::string fromId = readLine("First item ID: ");
    std::string toId = readLine("Second item ID: ");
    showResult(manager.addLink(fromId, toId));
}

void ConsoleGame::unlinkItems()
{
    std::string fromId = readLine("First item ID: ");
    std::string toId = readLine("Second item ID: ");
    showResult(manager.removeLink(fromId, toId));
}

void ConsoleGame::exploreBoard(bool depthFirst) const
{
    std::string order;
    Result result = manager.exploreBoard(readLine("Start from ID: "), depthFirst, order);
    showResult(result);
    if (result.success) {
        std::cout << "  " << order << "\n";
    }
}

void ConsoleGame::showConnection() const
{
    std::string fromId = readLine("From ID: ");
    std::string toId = readLine("To ID: ");
    std::string path;
    Result result = manager.findConnection(fromId, toId, path);
    showResult(result);
    if (result.success) {
        std::cout << "  " << path << "\n";
    }
}

void ConsoleGame::showMostConnected() const
{
    VertexInfo info;
    showResult(manager.mostConnected(info));
}

void ConsoleGame::undoLastAction()
{
    showResult(manager.undo());
}

void ConsoleGame::showSuspects() const
{
    std::string caseId = manager.openCaseId();
    for (int i = 0; i < manager.people().count(caseId); i++) {
        Person person;
        if (manager.people().getAt(caseId, i, person) && person.type == "Suspect") {
            std::cout << person.personId << " | " << person.name << " | " << person.role << "\n";
        }
    }
}

bool ConsoleGame::finalConclusion()
{
    std::string caseId = manager.openCaseId();
    printTitle("FINAL CONCLUSION");
    std::cout << "Suspects:\n";
    showSuspects();

    std::string suspectId = readLine("\nWho is the culprit? Enter a suspect ID (or press Enter to go back): ");
    if (suspectId.empty()) {
        return false;
    }

    Person suspect;
    if (!manager.people().searchPerson(caseId, suspectId, suspect)) {
        std::cout << "  [!] Person not found.\n";
        return false;
    }
    if (suspect.type != "Suspect") {
        std::cout << "  [!] Please choose a suspect.\n";
        return false;
    }
    if (!confirm("Submitting will close this case. Are you sure?")) {
        return false;
    }

    bool correct = false;
    Solution solution;
    Result result = manager.submitConclusion(suspectId, correct, solution);
    if (!result.success) {
        showResult(result);
        return false;
    }

    Person culprit;
    std::string culpritName = solution.culpritId;
    if (manager.people().searchPerson(caseId, solution.culpritId, culprit)) {
        culpritName = culprit.name;
    }

    printTitle(result.message);
    std::cout << (correct ? "  Well done, detective. You found the culprit.\n"
        : "  Your accusation was wrong.\n");
    std::cout << "  The culprit was " << culpritName << ".\n\n";
    std::cout << "  " << solution.explanation << "\n";
    return true;
}