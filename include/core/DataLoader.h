#pragma once

#include <string>
#include "ds/CaseList.h"
#include "ds/ClueGraph.h"
#include "ds/EvidenceList.h"
#include "ds/PersonList.h"
#include "models/Solution.h"

struct LoadReport
{
    int loaded = 0;
    int skipped = 0;
    std::string errors;
};

class DataLoader
{
public:
    static LoadReport loadCases(const std::string& path, CaseList& cases);
    static LoadReport loadPeople(const std::string& path, const CaseList& cases, PersonList& people);
    static LoadReport loadEvidence(const std::string& path, const CaseList& cases, EvidenceList& evidence);
    static LoadReport loadSolutions(const std::string& path, const CaseList& cases, const PersonList& people,
        Solution solutions[], int maxCount, int& count);
    static LoadReport loadConnections(const std::string& path, ClueGraph& graph);
};