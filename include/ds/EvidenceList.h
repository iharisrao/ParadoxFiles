#pragma once

#include <ostream>
#include <string>
#include "models/Evidence.h"

class EvidenceList
{
public:
    EvidenceList();
    ~EvidenceList();

    EvidenceList(const EvidenceList&) = delete;
    EvidenceList& operator=(const EvidenceList&) = delete;

    bool addEvidence(const Evidence& evidence);
    bool deleteEvidence(const std::string& caseId, const std::string& evidenceId);
    bool searchEvidence(const std::string& caseId, const std::string& evidenceId, Evidence& result) const;
    bool updateEvidence(const std::string& caseId, const std::string& evidenceId, const Evidence& updated);
    bool exists(const std::string& caseId, const std::string& evidenceId) const;

    int indexOf(const std::string& caseId, const std::string& evidenceId) const;
    bool insertAt(int position, const Evidence& evidence);
    int removeByCase(const std::string& caseId);

    int count() const;
    int count(const std::string& caseId) const;
    bool getAt(const std::string& caseId, int index, Evidence& result) const;
    bool isEmpty() const;
    void clear();

    bool first(const std::string& caseId);
    bool next(const std::string& caseId);
    bool previous(const std::string& caseId);
    bool hasNext(const std::string& caseId) const;
    bool hasPrevious(const std::string& caseId) const;
    bool current(Evidence& result) const;
    bool moveTo(const std::string& caseId, const std::string& evidenceId);
    int cursorIndex(const std::string& caseId) const;

    void displayForward(const std::string& caseId, std::ostream& out) const;
    void displayBackward(const std::string& caseId, std::ostream& out) const;
    void displayChain(std::ostream& out) const;
    bool checkLinks() const;

private:
    struct Node
    {
        Evidence data;
        Node* prev;
        Node* next;
    };

    Node* findNode(const std::string& caseId, const std::string& evidenceId) const;
    Node* nextInCase(Node* node, const std::string& caseId) const;
    Node* previousInCase(Node* node, const std::string& caseId) const;
    void unlink(Node* node);

    Node* head;
    Node* tail;
    Node* cursor;
    int nodeCount;
};
