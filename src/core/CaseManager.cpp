#include "core/CaseManager.h"
#include "core/TextUtils.h"

#include <cctype>

CaseManager::CaseManager()
    : solutionCount(0)
{
}

Result CaseManager::ok(const std::string& message)
{
    Result result;
    result.success = true;
    result.message = message;
    return result;
}

Result CaseManager::fail(const std::string& message)
{
    Result result;
    result.success = false;
    result.message = message;
    return result;
}

bool CaseManager::isValidId(const std::string& id)
{
    if (id.empty()) {
        return false;
    }
    for (char letter : id) {
        if (!std::isalnum(static_cast<unsigned char>(letter))) {
            return false;
        }
    }
    return true;
}

void CaseManager::addReport(LoadReport& total, const LoadReport& part)
{
    total.loaded += part.loaded;
    total.skipped += part.skipped;
    total.errors += part.errors;
}

LoadReport CaseManager::loadData(const std::string& folder)
{
    closeCase();
    caseList.clear();
    personList.clear();
    evidenceList.clear();
    clueGraph.clear();
    solutionCount = 0;

    LoadReport total;
    addReport(total, DataLoader::loadCases(folder + "/cases.txt", caseList));
    addReport(total, DataLoader::loadPeople(folder + "/people.txt", caseList, personList));
    addReport(total, DataLoader::loadEvidence(folder + "/evidence.txt", caseList, evidenceList));
    addReport(total, DataLoader::loadSolutions(folder + "/solutions.txt", caseList, personList,
        solutions, MAX_SOLUTIONS, solutionCount));
    addBoardVertices(folder, total);
    addReport(total, DataLoader::loadConnections(folder + "/connections.txt", clueGraph));
    return total;
}

void CaseManager::addBoardVertices(const std::string& folder, LoadReport& report)
{
    for (int c = 0; c < caseList.count(); c++) {
        CaseRecord record;
        if (!caseList.getAt(c, record)) {
            continue;
        }

        int totalPeople = personList.count(record.caseId);
        for (int i = 0; i < totalPeople; i++) {
            Person person;
            if (personList.getAt(record.caseId, i, person)) {
                clueGraph.addVertex(record.caseId, person.personId, person.name, "Person");
            }
        }

        int i = 0;
        while (i < evidenceList.count(record.caseId)) {
            Evidence item;
            if (!evidenceList.getAt(record.caseId, i, item)) {
                break;
            }
            if (clueGraph.addVertex(record.caseId, item.evidenceId, item.title, "Evidence")) {
                i++;
                continue;
            }
            evidenceList.deleteEvidence(record.caseId, item.evidenceId);
            report.loaded--;
            report.skipped++;
            report.errors += folder + "/evidence.txt: " + item.evidenceId + " in " + record.caseId
                + " is already used by a person\n";
        }
    }
}

Result CaseManager::addCase(const CaseRecord& record)
{
    if (TextUtils::isBlank(record.caseId)) {
        return fail("Please enter a case ID.");
    }
    if (TextUtils::isBlank(record.title)) {
        return fail("Please enter a case title.");
    }

    CaseRecord clean = record;
    clean.caseId = TextUtils::trim(record.caseId);

    if (!isValidId(clean.caseId)) {
        return fail("IDs can only use letters and numbers.");
    }
    if (caseList.exists(clean.caseId)) {
        return fail("This case ID already exists.");
    }

    caseList.addCase(clean);
    return ok("Case added successfully.");
}

Result CaseManager::updateCase(const std::string& caseId, const CaseRecord& updated)
{
    if (!caseList.exists(caseId)) {
        return fail("Case not found.");
    }
    if (TextUtils::isBlank(updated.title)) {
        return fail("Please enter a case title.");
    }

    caseList.updateCase(caseId, updated);
    if (caseId == currentCaseId) {
        rebuildCaseTree();
    }
    return ok("Case updated successfully.");
}

Result CaseManager::deleteCase(const std::string& caseId)
{
    if (!caseList.exists(caseId)) {
        return fail("Case not found.");
    }

    personList.removeByCase(caseId);
    evidenceList.removeByCase(caseId);
    clueGraph.removeCase(caseId);
    caseList.deleteCase(caseId);

    if (caseId == currentCaseId) {
        closeCase();
    }
    return ok("Case deleted. This cannot be undone.");
}

bool CaseManager::nextCase()
{
    return caseList.nextCase();
}

Result CaseManager::openCase(const std::string& caseId)
{
    if (!caseList.moveTo(caseId)) {
        return fail("Case not found.");
    }

    currentCaseId = caseId;
    undoStack.clear();
    witnessQueue.clear();
    rebuildEvidenceIndex();
    rebuildCaseTree();
    evidenceList.first(currentCaseId);
    return ok("New case opened. Undo history cleared.");
}

bool CaseManager::hasOpenCase() const
{
    return !currentCaseId.empty();
}

std::string CaseManager::openCaseId() const
{
    return currentCaseId;
}

bool CaseManager::idInUse(const std::string& id) const
{
    return personList.exists(currentCaseId, id) || evidenceList.exists(currentCaseId, id);
}

Result CaseManager::addPerson(const Person& person)
{
    if (!hasOpenCase()) {
        return fail("Open a case first.");
    }
    if (TextUtils::isBlank(person.personId)) {
        return fail("Please enter a person ID.");
    }
    if (TextUtils::isBlank(person.name)) {
        return fail("Please enter a name.");
    }
    if (person.type != "Suspect" && person.type != "Witness") {
        return fail("Type must be Suspect or Witness.");
    }

    Person clean = person;
    clean.personId = TextUtils::trim(person.personId);
    clean.caseId = currentCaseId;
    clean.interviewed = false;

    if (!isValidId(clean.personId)) {
        return fail("IDs can only use letters and numbers.");
    }
    if (idInUse(clean.personId)) {
        return fail("This ID already exists in this case.");
    }

    personList.addPerson(clean);
    caseTree.addPerson(clean.personId, clean.name, clean.type);
    clueGraph.addVertex(currentCaseId, clean.personId, clean.name, "Person");

    Action action;
    action.type = ActionType::AddPerson;
    action.caseId = currentCaseId;
    action.label = "Added " + clean.personId;
    action.newPerson = clean;
    undoStack.push(action);

    return ok("Person added successfully.");
}

Result CaseManager::updatePerson(const std::string& personId, const Person& updated)
{
    Person old;
    if (!personList.searchPerson(currentCaseId, personId, old)) {
        return fail("Person not found.");
    }
    if (TextUtils::isBlank(updated.name)) {
        return fail("Please enter a name.");
    }
    if (updated.type != "Suspect" && updated.type != "Witness") {
        return fail("Type must be Suspect or Witness.");
    }
    if (updated.type != "Witness" && witnessQueue.contains(personId)) {
        return fail("This witness is waiting for an interview.");
    }

    Person clean = updated;
    clean.personId = old.personId;
    clean.caseId = currentCaseId;
    clean.interviewed = old.interviewed;

    personList.updatePerson(currentCaseId, personId, clean);
    clueGraph.updateLabel(currentCaseId, clean.personId, clean.name);
    if (old.name != clean.name || old.type != clean.type) {
        rebuildCaseTree();
    }

    Action action;
    action.type = ActionType::UpdatePerson;
    action.caseId = currentCaseId;
    action.label = "Updated " + personId;
    action.oldPerson = old;
    action.newPerson = clean;
    undoStack.push(action);

    return ok("Person updated successfully.");
}

Result CaseManager::deletePerson(const std::string& personId)
{
    Person old;
    if (!personList.searchPerson(currentCaseId, personId, old)) {
        return fail("Person not found.");
    }
    if (witnessQueue.contains(personId)) {
        return fail("This witness is waiting for an interview.");
    }

    Action action;
    if (!saveLinks(old.personId, action)) {
        return fail("This person has too many board links. Remove some links first.");
    }

    int position = personList.indexOf(currentCaseId, personId);
    personList.deletePerson(currentCaseId, personId);
    caseTree.removeRecord(old.personId);
    clueGraph.removeVertex(currentCaseId, old.personId);

    action.type = ActionType::DeletePerson;
    action.caseId = currentCaseId;
    action.label = "Deleted " + personId;
    action.oldPerson = old;
    action.position = position;
    undoStack.push(action);

    return ok("Person deleted.");
}

Result CaseManager::addEvidence(const Evidence& evidence)
{
    if (!hasOpenCase()) {
        return fail("Open a case first.");
    }
    if (TextUtils::isBlank(evidence.evidenceId)) {
        return fail("Please enter an evidence ID.");
    }
    if (TextUtils::isBlank(evidence.title)) {
        return fail("Please enter a title.");
    }

    Evidence clean = evidence;
    clean.evidenceId = TextUtils::trim(evidence.evidenceId);
    clean.caseId = currentCaseId;

    if (!isValidId(clean.evidenceId)) {
        return fail("IDs can only use letters and numbers.");
    }
    if (idInUse(clean.evidenceId)) {
        return fail("This ID already exists in this case.");
    }

    evidenceList.addEvidence(clean);
    evidenceBst.insert(clean.title, clean.evidenceId);
    caseTree.addEvidence(clean.evidenceId, clean.title, clean.category);
    clueGraph.addVertex(currentCaseId, clean.evidenceId, clean.title, "Evidence");

    Action action;
    action.type = ActionType::AddEvidence;
    action.caseId = currentCaseId;
    action.label = "Added " + clean.evidenceId;
    action.newEvidence = clean;
    undoStack.push(action);

    return ok("Evidence added successfully.");
}

Result CaseManager::updateEvidence(const std::string& evidenceId, const Evidence& updated)
{
    Evidence old;
    if (!evidenceList.searchEvidence(currentCaseId, evidenceId, old)) {
        return fail("Evidence not found.");
    }
    if (TextUtils::isBlank(updated.title)) {
        return fail("Please enter a title.");
    }

    Evidence clean = updated;
    clean.evidenceId = old.evidenceId;
    clean.caseId = currentCaseId;

    evidenceList.updateEvidence(currentCaseId, evidenceId, clean);
    if (old.title != clean.title) {
        evidenceBst.remove(old.title, evidenceId);
        evidenceBst.insert(clean.title, evidenceId);
    }
    clueGraph.updateLabel(currentCaseId, clean.evidenceId, clean.title);
    if (old.title != clean.title || old.category != clean.category) {
        rebuildCaseTree();
    }

    Action action;
    action.type = ActionType::UpdateEvidence;
    action.caseId = currentCaseId;
    action.label = "Updated " + evidenceId;
    action.oldEvidence = old;
    action.newEvidence = clean;
    undoStack.push(action);

    return ok("Evidence updated successfully.");
}

Result CaseManager::deleteEvidence(const std::string& evidenceId)
{
    Evidence old;
    if (!evidenceList.searchEvidence(currentCaseId, evidenceId, old)) {
        return fail("Evidence not found.");
    }

    Action action;
    if (!saveLinks(old.evidenceId, action)) {
        return fail("This evidence has too many board links. Remove some links first.");
    }

    int position = evidenceList.indexOf(currentCaseId, evidenceId);
    evidenceList.deleteEvidence(currentCaseId, evidenceId);
    evidenceBst.remove(old.title, evidenceId);
    caseTree.removeRecord(old.evidenceId);
    clueGraph.removeVertex(currentCaseId, old.evidenceId);

    action.type = ActionType::DeleteEvidence;
    action.caseId = currentCaseId;
    action.label = "Deleted " + evidenceId;
    action.oldEvidence = old;
    action.position = position;
    undoStack.push(action);

    return ok("Evidence deleted.");
}

bool CaseManager::findEvidenceByTitle(const std::string& title, Evidence& result) const
{
    std::string evidenceId;
    if (!evidenceBst.searchByTitle(TextUtils::trim(title), evidenceId)) {
        return false;
    }
    return evidenceList.searchEvidence(currentCaseId, evidenceId, result);
}

bool CaseManager::firstEvidence()
{
    return evidenceList.first(currentCaseId);
}

bool CaseManager::nextEvidence()
{
    return evidenceList.next(currentCaseId);
}

bool CaseManager::previousEvidence()
{
    return evidenceList.previous(currentCaseId);
}

std::string CaseManager::nameOf(const std::string& id) const
{
    Person person;
    if (personList.searchPerson(currentCaseId, id, person)) {
        return person.name;
    }
    Evidence item;
    if (evidenceList.searchEvidence(currentCaseId, id, item)) {
        return item.title;
    }
    return id;
}

bool CaseManager::saveLinks(const std::string& id, Action& action) const
{
    action.savedLinkCount = 0;
    int total = clueGraph.degree(currentCaseId, id);
    if (total > MAX_SAVED_LINKS) {
        return false;
    }

    for (int i = 0; i < total; i++) {
        std::string neighbourId;
        if (clueGraph.neighbourAt(currentCaseId, id, i, neighbourId)) {
            action.savedLinks[action.savedLinkCount] = neighbourId;
            action.savedLinkCount++;
        }
    }
    return true;
}

void CaseManager::restoreLinks(const Action& action, const std::string& id)
{
    for (int i = 0; i < action.savedLinkCount; i++) {
        clueGraph.addEdge(action.caseId, id, action.savedLinks[i]);
    }
}

Result CaseManager::addLink(const std::string& fromId, const std::string& toId)
{
    if (!hasOpenCase()) {
        return fail("Open a case first.");
    }

    std::string from = TextUtils::trim(fromId);
    std::string to = TextUtils::trim(toId);

    if (!clueGraph.hasVertex(currentCaseId, from) || !clueGraph.hasVertex(currentCaseId, to)) {
        return fail("Person or evidence not found.");
    }
    if (from == to) {
        return fail("An item cannot be linked to itself.");
    }
    if (clueGraph.hasEdge(currentCaseId, from, to)) {
        return fail("These items are already linked.");
    }

    clueGraph.addEdge(currentCaseId, from, to);

    Action action;
    action.type = ActionType::AddLink;
    action.caseId = currentCaseId;
    action.label = "Linked " + from + " and " + to;
    action.linkFrom = from;
    action.linkTo = to;
    undoStack.push(action);

    return ok("Linked " + nameOf(from) + " and " + nameOf(to) + ".");
}

Result CaseManager::removeLink(const std::string& fromId, const std::string& toId)
{
    if (!hasOpenCase()) {
        return fail("Open a case first.");
    }

    std::string from = TextUtils::trim(fromId);
    std::string to = TextUtils::trim(toId);

    if (!clueGraph.hasVertex(currentCaseId, from) || !clueGraph.hasVertex(currentCaseId, to)) {
        return fail("Person or evidence not found.");
    }
    if (!clueGraph.hasEdge(currentCaseId, from, to)) {
        return fail("These items are not linked.");
    }

    clueGraph.removeEdge(currentCaseId, from, to);

    Action action;
    action.type = ActionType::RemoveLink;
    action.caseId = currentCaseId;
    action.label = "Unlinked " + from + " and " + to;
    action.linkFrom = from;
    action.linkTo = to;
    undoStack.push(action);

    return ok("Removed the link between " + nameOf(from) + " and " + nameOf(to) + ".");
}

Result CaseManager::exploreBoard(const std::string& startId, bool depthFirst, std::string& order) const
{
    order.clear();
    if (!hasOpenCase()) {
        return fail("Open a case first.");
    }

    std::string start = TextUtils::trim(startId);
    if (!clueGraph.hasVertex(currentCaseId, start)) {
        return fail("Person or evidence not found.");
    }

    if (depthFirst) {
        order = clueGraph.dfs(currentCaseId, start);
        return ok("DFS order from " + nameOf(start) + ".");
    }
    order = clueGraph.bfs(currentCaseId, start);
    return ok("BFS order from " + nameOf(start) + ".");
}

Result CaseManager::findConnection(const std::string& fromId, const std::string& toId, std::string& path) const
{
    path.clear();
    if (!hasOpenCase()) {
        return fail("Open a case first.");
    }

    std::string from = TextUtils::trim(fromId);
    std::string to = TextUtils::trim(toId);

    if (!clueGraph.hasVertex(currentCaseId, from) || !clueGraph.hasVertex(currentCaseId, to)) {
        return fail("Person or evidence not found.");
    }
    if (from == to) {
        return fail("Choose two different items.");
    }
    if (!clueGraph.findPath(currentCaseId, from, to, path)) {
        return fail(nameOf(from) + " and " + nameOf(to) + " are not connected.");
    }
    return ok("Connection found.");
}

Result CaseManager::mostConnected(VertexInfo& info) const
{
    if (!hasOpenCase()) {
        return fail("Open a case first.");
    }
    if (!clueGraph.mostConnected(currentCaseId, info)) {
        return fail("The board is empty.");
    }
    if (info.degree == 0) {
        return fail("There are no links on the board yet.");
    }
    return ok(info.label + " has the most links (" + std::to_string(info.degree) + ").");
}

Result CaseManager::undo()
{
    Action action;
    if (!undoStack.pop(action)) {
        return fail("Nothing to undo.");
    }

    switch (action.type) {
    case ActionType::AddPerson:
        if (witnessQueue.contains(action.newPerson.personId)) {
            undoStack.push(action);
            return fail("This witness is waiting for an interview.");
        }
        personList.deletePerson(action.caseId, action.newPerson.personId);
        caseTree.removeRecord(action.newPerson.personId);
        clueGraph.removeVertex(action.caseId, action.newPerson.personId);
        return ok(action.newPerson.personId + " removed.");

    case ActionType::DeletePerson:
        personList.insertAt(action.position, action.oldPerson);
        clueGraph.addVertex(action.caseId, action.oldPerson.personId, action.oldPerson.name, "Person");
        restoreLinks(action, action.oldPerson.personId);
        rebuildCaseTree();
        return ok(action.oldPerson.personId + " restored to position " + std::to_string(action.position + 1) + ".");

    case ActionType::UpdatePerson: {
        Person restored = action.oldPerson;
        Person current;
        if (personList.searchPerson(action.caseId, restored.personId, current)) {
            restored.interviewed = current.interviewed;
        }
        if (restored.type != "Witness" && witnessQueue.contains(restored.personId)) {
            undoStack.push(action);
            return fail("This witness is waiting for an interview.");
        }
        personList.updatePerson(action.caseId, restored.personId, restored);
        clueGraph.updateLabel(action.caseId, restored.personId, restored.name);
        rebuildCaseTree();
        return ok(restored.personId + " changes undone.");
    }

    case ActionType::AddEvidence:
        evidenceList.deleteEvidence(action.caseId, action.newEvidence.evidenceId);
        evidenceBst.remove(action.newEvidence.title, action.newEvidence.evidenceId);
        caseTree.removeRecord(action.newEvidence.evidenceId);
        clueGraph.removeVertex(action.caseId, action.newEvidence.evidenceId);
        return ok(action.newEvidence.evidenceId + " removed.");

    case ActionType::DeleteEvidence:
        evidenceList.insertAt(action.position, action.oldEvidence);
        evidenceBst.insert(action.oldEvidence.title, action.oldEvidence.evidenceId);
        clueGraph.addVertex(action.caseId, action.oldEvidence.evidenceId, action.oldEvidence.title, "Evidence");
        restoreLinks(action, action.oldEvidence.evidenceId);
        rebuildCaseTree();
        return ok(action.oldEvidence.evidenceId + " restored to position " + std::to_string(action.position + 1) + ".");

    case ActionType::UpdateEvidence:
        evidenceList.updateEvidence(action.caseId, action.oldEvidence.evidenceId, action.oldEvidence);
        if (action.oldEvidence.title != action.newEvidence.title) {
            evidenceBst.remove(action.newEvidence.title, action.newEvidence.evidenceId);
            evidenceBst.insert(action.oldEvidence.title, action.oldEvidence.evidenceId);
        }
        clueGraph.updateLabel(action.caseId, action.oldEvidence.evidenceId, action.oldEvidence.title);
        rebuildCaseTree();
        return ok(action.oldEvidence.evidenceId + " changes undone.");

    case ActionType::AddLink:
        clueGraph.removeEdge(action.caseId, action.linkFrom, action.linkTo);
        return ok("Link between " + nameOf(action.linkFrom) + " and " + nameOf(action.linkTo) + " removed.");

    case ActionType::RemoveLink:
        clueGraph.addEdge(action.caseId, action.linkFrom, action.linkTo);
        return ok("Link between " + nameOf(action.linkFrom) + " and " + nameOf(action.linkTo) + " restored.");

    default:
        return fail("This action cannot be undone.");
    }
}

bool CaseManager::canUndo() const
{
    return !undoStack.isEmpty();
}

std::string CaseManager::lastActionLabel() const
{
    Action action;
    if (undoStack.peek(action)) {
        return action.label;
    }
    return "";
}

Result CaseManager::requestInterview(const std::string& personId)
{
    Person person;
    if (!personList.searchPerson(currentCaseId, personId, person)) {
        return fail("Person not found.");
    }
    if (person.type != "Witness") {
        return fail("Only witnesses can be interviewed.");
    }
    if (person.interviewed) {
        return fail("This witness has already been interviewed.");
    }
    if (witnessQueue.contains(personId)) {
        return fail("This witness is already in the queue.");
    }

    witnessQueue.enqueue(personId);
    return ok(person.name + " added to the interview queue.");
}

Result CaseManager::interviewNext(Person& witness)
{
    std::string personId;
    if (!witnessQueue.dequeue(personId)) {
        return fail("There are no witnesses waiting for an interview.");
    }
    if (!personList.searchPerson(currentCaseId, personId, witness)) {
        return fail("Person not found.");
    }

    witness.interviewed = true;
    personList.updatePerson(currentCaseId, personId, witness);
    return ok("Interview with " + witness.name + " complete.");
}

bool CaseManager::addSolution(const Solution& solution)
{
    if (TextUtils::isBlank(solution.caseId) || TextUtils::isBlank(solution.culpritId)) {
        return false;
    }

    for (int i = 0; i < solutionCount; i++) {
        if (solutions[i].caseId == solution.caseId) {
            solutions[i] = solution;
            return true;
        }
    }

    if (solutionCount >= MAX_SOLUTIONS) {
        return false;
    }

    solutions[solutionCount] = solution;
    solutionCount++;
    return true;
}

bool CaseManager::findSolution(const std::string& caseId, Solution& result) const
{
    for (int i = 0; i < solutionCount; i++) {
        if (solutions[i].caseId == caseId) {
            result = solutions[i];
            return true;
        }
    }
    return false;
}

Result CaseManager::submitConclusion(const std::string& suspectId, bool& correct, Solution& revealed)
{
    correct = false;

    Person suspect;
    if (!personList.searchPerson(currentCaseId, suspectId, suspect)) {
        return fail("Person not found.");
    }
    if (suspect.type != "Suspect") {
        return fail("Please choose a suspect.");
    }
    if (!findSolution(currentCaseId, revealed)) {
        return fail("No solution found for this case.");
    }

    correct = (suspect.personId == revealed.culpritId);

    CaseRecord record;
    if (caseList.searchCase(currentCaseId, record)) {
        record.status = correct ? "Solved" : "Not Proven";
        caseList.updateCase(currentCaseId, record);
    }

    closeCase();
    return ok(correct ? "CASE SOLVED" : "NOT PROVEN");
}

const CaseList& CaseManager::cases() const
{
    return caseList;
}

const PersonList& CaseManager::people() const
{
    return personList;
}

const EvidenceList& CaseManager::evidence() const
{
    return evidenceList;
}

const EvidenceBST& CaseManager::evidenceIndex() const
{
    return evidenceBst;
}

const Queue<std::string>& CaseManager::interviewQueue() const
{
    return witnessQueue;
}

const CaseTree& CaseManager::caseFileTree() const
{
    return caseTree;
}

const ClueGraph& CaseManager::board() const
{
    return clueGraph;
}

void CaseManager::rebuildEvidenceIndex()
{
    evidenceBst.clear();
    int total = evidenceList.count(currentCaseId);
    for (int i = 0; i < total; i++) {
        Evidence item;
        if (evidenceList.getAt(currentCaseId, i, item)) {
            evidenceBst.insert(item.title, item.evidenceId);
        }
    }
}

void CaseManager::rebuildCaseTree()
{
    CaseRecord record;
    if (!caseList.searchCase(currentCaseId, record)) {
        caseTree.clear();
        return;
    }

    caseTree.setCase(record.caseId, record.title);

    int totalPeople = personList.count(currentCaseId);
    for (int i = 0; i < totalPeople; i++) {
        Person person;
        if (personList.getAt(currentCaseId, i, person)) {
            caseTree.addPerson(person.personId, person.name, person.type);
        }
    }

    int totalEvidence = evidenceList.count(currentCaseId);
    for (int i = 0; i < totalEvidence; i++) {
        Evidence item;
        if (evidenceList.getAt(currentCaseId, i, item)) {
            caseTree.addEvidence(item.evidenceId, item.title, item.category);
        }
    }
}

void CaseManager::closeCase()
{
    currentCaseId.clear();
    undoStack.clear();
    witnessQueue.clear();
    evidenceBst.clear();
    caseTree.clear();
}