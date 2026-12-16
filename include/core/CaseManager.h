#pragma once

#include <string>
#include "core/DataLoader.h"
#include "models/Action.h"
#include "models/CaseRecord.h"
#include "models/Evidence.h"
#include "models/Person.h"
#include "models/Solution.h"
#include "ds/CaseList.h"
#include "ds/CaseTree.h"
#include "ds/ClueGraph.h"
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

    LoadReport loadData(const std::string& folder);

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

    Result addLink(const std::string& fromId, const std::string& toId);
    Result removeLink(const std::string& fromId, const std::string& toId);
    Result exploreBoard(const std::string& startId, bool depthFirst, std::string& order) const;
    Result findConnection(const std::string& fromId, const std::string& toId, std::string& path) const;
    Result mostConnected(VertexInfo& info) const;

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
    const CaseTree& caseFileTree() const;
    const ClueGraph& board() const;

private:
    static Result ok(const std::string& message);
    static Result fail(const std::string& message);
    static bool isValidId(const std::string& id);
    static void addReport(LoadReport& total, const LoadReport& part);

    bool idInUse(const std::string& id) const;
    std::string nameOf(const std::string& id) const;
    bool saveLinks(const std::string& id, Action& action) const;
    void restoreLinks(const Action& action, const std::string& id);
    void addBoardVertices(const std::string& folder, LoadReport& report);
    bool findSolution(const std::string& caseId, Solution& result) const;
    void rebuildEvidenceIndex();
    void rebuildCaseTree();
    void closeCase();

    CaseList caseList;
    PersonList personList;
    EvidenceList evidenceList;
    EvidenceBST evidenceBst;
    CaseTree caseTree;
    ClueGraph clueGraph;
    Stack<Action> undoStack;
    Queue<std::string> witnessQueue;
    Solution solutions[MAX_SOLUTIONS];
    int solutionCount;
    std::string currentCaseId;
};