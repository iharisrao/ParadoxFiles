#pragma once

#include <string>
#include "models/Action.h"
#include "models/CaseRecord.h"
#include "models/Evidence.h"
#include "models/Person.h"
#include "models/Solution.h"
#include "ds/CaseList.h"
#include "ds/EvidenceBST.h"
#include "ds/EvidenceList.h"
#include "ds/PersonList.h"
#include "ds/Queue.h"
#include "ds/Stack.h"

const int MAX_SOLUTIONS = 20;

struct Result
{
    bool success = false;
    std::string message;
};

class CaseManager
{
public:
    CaseManager();

    CaseManager(const CaseManager&) = delete;
    CaseManager& operator=(const CaseManager&) = delete;

    Result addCase(const CaseRecord& record);
    Result updateCase(const std::string& caseId, const CaseRecord& updated);
    Result deleteCase(const std::string& caseId);
    bool nextCase();
    Result openCase(const std::string& caseId);
    bool hasOpenCase() const;
    std::string openCaseId() const;

    Result addPerson(const Person& person);
    Result updatePerson(const std::string& personId, const Person& updated);
    Result deletePerson(const std::string& personId);

    Result addEvidence(const Evidence& evidence);
    Result updateEvidence(const std::string& evidenceId, const Evidence& updated);
    Result deleteEvidence(const std::string& evidenceId);
    bool findEvidenceByTitle(const std::string& title, Evidence& result) const;
    bool firstEvidence();
    bool nextEvidence();
    bool previousEvidence();

    Result undo();
    bool canUndo() const;
    std::string lastActionLabel() const;

    Result requestInterview(const std::string& personId);
    Result interviewNext(Person& witness);

    bool addSolution(const Solution& solution);
    Result submitConclusion(const std::string& suspectId, bool& correct, Solution& revealed);

    const CaseList& cases() const;
    const PersonList& people() const;
    const EvidenceList& evidence() const;
    const EvidenceBST& evidenceIndex() const;
    const Queue<std::string>& interviewQueue() const;

private:
    static Result ok(const std::string& message);
    static Result fail(const std::string& message);

    bool findSolution(const std::string& caseId, Solution& result) const;
    void rebuildEvidenceIndex();
    void closeCase();

    CaseList caseList;
    PersonList personList;
    EvidenceList evidenceList;
    EvidenceBST evidenceBst;
    Stack<Action> undoStack;
    Queue<std::string> witnessQueue;
    Solution solutions[MAX_SOLUTIONS];
    int solutionCount;
    std::string currentCaseId;
};