#include "core/CaseManager.h"
#include "core/TextUtils.h"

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
    return ok("Case updated successfully.");
}

Result CaseManager::deleteCase(const std::string& caseId)
{
    if (!caseList.exists(caseId)) {
        return fail("Case not found.");
    }

    personList.removeByCase(caseId);
    evidenceList.removeByCase(caseId);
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

    if (personList.exists(currentCaseId, clean.personId)) {
        return fail("This ID already exists in this case.");
    }

    personList.addPerson(clean);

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

    int position = personList.indexOf(currentCaseId, personId);
    personList.deletePerson(currentCaseId, personId);

    Action action;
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

    if (evidenceList.exists(currentCaseId, clean.evidenceId)) {
        return fail("This ID already exists in this case.");
    }

    evidenceList.addEvidence(clean);
    evidenceBst.insert(clean.title, clean.evidenceId);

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

    int position = evidenceList.indexOf(currentCaseId, evidenceId);
    evidenceList.deleteEvidence(currentCaseId, evidenceId);
    evidenceBst.remove(old.title, evidenceId);

    Action action;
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
        return ok(action.newPerson.personId + " removed.");

    case ActionType::DeletePerson:
        personList.insertAt(action.position, action.oldPerson);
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
        return ok(restored.personId + " changes undone.");
    }

    case ActionType::AddEvidence:
        evidenceList.deleteEvidence(action.caseId, action.newEvidence.evidenceId);
        evidenceBst.remove(action.newEvidence.title, action.newEvidence.evidenceId);
        return ok(action.newEvidence.evidenceId + " removed.");

    case ActionType::DeleteEvidence:
        evidenceList.insertAt(action.position, action.oldEvidence);
        evidenceBst.insert(action.oldEvidence.title, action.oldEvidence.evidenceId);
        return ok(action.oldEvidence.evidenceId + " restored to position " + std::to_string(action.position + 1) + ".");

    case ActionType::UpdateEvidence:
        evidenceList.updateEvidence(action.caseId, action.oldEvidence.evidenceId, action.oldEvidence);
        if (action.oldEvidence.title != action.newEvidence.title) {
            evidenceBst.remove(action.newEvidence.title, action.newEvidence.evidenceId);
            evidenceBst.insert(action.oldEvidence.title, action.oldEvidence.evidenceId);
        }
        return ok(action.oldEvidence.evidenceId + " changes undone.");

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

void CaseManager::closeCase()
{
    currentCaseId.clear();
    undoStack.clear();
    witnessQueue.clear();
    evidenceBst.clear();
}