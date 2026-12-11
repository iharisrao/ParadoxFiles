#pragma once
#include <ostream>
#include <string>
#include "models/CaseRecord.h"

class CaseList
{
public:
    CaseList();
    ~CaseList();
    CaseList(const CaseList&) = delete;
    CaseList& operator=(const CaseList&) = delete;

    bool addCase(const CaseRecord& record);
    bool deleteCase(const std::string& caseId);
    bool searchCase(const std::string& caseId, CaseRecord& result) const;
    bool updateCase(const std::string& caseId, const CaseRecord& updated);
    bool exists(const std::string& caseId) const;
    bool current(CaseRecord& result) const;
    bool nextCase();
    bool moveTo(const std::string& caseId);
    void resetToFirst();
    int count() const;
    bool getAt(int index, CaseRecord& result) const;
    bool isEmpty() const;
    void clear();
    void displayCases(std::ostream& out) const;
    void displayChain(std::ostream& out) const;
    bool checkLinks() const;

private:
    struct Node
    {
        CaseRecord data;
        Node* next;
    };

    Node* findNode(const std::string& caseId) const;
    Node* tail;
    Node* currentNode;
    int nodeCount;
};