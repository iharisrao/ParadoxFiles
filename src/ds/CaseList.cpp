#include "ds/CaseList.h"

CaseList::CaseList()
    : tail(nullptr), currentNode(nullptr), nodeCount(0)
{
}

CaseList::~CaseList()
{
    clear();
}

CaseList::Node* CaseList::findNode(const std::string& caseId) const
{
    if (tail == nullptr) {
        return nullptr;
    }

    Node* node = tail->next;
    do {
        if (node->data.caseId == caseId) {
            return node;
        }
        node = node->next;
    } while (node != tail->next);

    return nullptr;
}

bool CaseList::addCase(const CaseRecord& record)
{
    if (findNode(record.caseId) != nullptr) {
        return false;
    }

    Node* newNode = new Node;
    newNode->data = record;

    if (tail == nullptr) {
        newNode->next = newNode;
        tail = newNode;
        currentNode = newNode;
    }
    else {
        newNode->next = tail->next;
        tail->next = newNode;
        tail = newNode;
    }
    nodeCount++;
    return true;
}

bool CaseList::deleteCase(const std::string& caseId)
{
    if (tail == nullptr) {
        return false;
    }

    Node* previous = tail;
    Node* node = tail->next;
    do {
        if (node->data.caseId == caseId) {
            break;
        }
        previous = node;
        node = node->next;
    } while (node != tail->next);

    if (node->data.caseId != caseId) {
        return false;
    }

    if (nodeCount == 1) {
        delete node;
        tail = nullptr;
        currentNode = nullptr;
        nodeCount = 0;
        return true;
    }

    previous->next = node->next;
    if (node == tail) {
        tail = previous;
    }
    if (currentNode == node) {
        currentNode = node->next;
    }

    delete node;
    nodeCount--;
    return true;
}

bool CaseList::searchCase(const std::string& caseId, CaseRecord& result) const
{
    Node* node = findNode(caseId);
    if (node == nullptr) {
        return false;
    }
    result = node->data;
    return true;
}

bool CaseList::updateCase(const std::string& caseId, const CaseRecord& updated)
{
    Node* node = findNode(caseId);
    if (node == nullptr) {
        return false;
    }
    node->data = updated;
    node->data.caseId = caseId;
    return true;
}

bool CaseList::exists(const std::string& caseId) const
{
    return findNode(caseId) != nullptr;
}

bool CaseList::current(CaseRecord& result) const
{
    if (currentNode == nullptr) {
        return false;
    }
    result = currentNode->data;
    return true;
}

bool CaseList::nextCase()
{
    if (currentNode == nullptr) {
        return false;
    }
    currentNode = currentNode->next;
    return true;
}

bool CaseList::moveTo(const std::string& caseId)
{
    Node* node = findNode(caseId);
    if (node == nullptr) {
        return false;
    }
    currentNode = node;
    return true;
}

void CaseList::resetToFirst()
{
    if (tail == nullptr) {
        currentNode = nullptr;
    }
    else {
        currentNode = tail->next;
    }
}

int CaseList::count() const
{
    return nodeCount;
}

bool CaseList::getAt(int index, CaseRecord& result) const
{
    if (index < 0 || index >= nodeCount) {
        return false;
    }

    Node* node = tail->next;
    for (int i = 0; i < index; i++) {
        node = node->next;
    }
    result = node->data;
    return true;
}

bool CaseList::isEmpty() const
{
    return tail == nullptr;
}

void CaseList::clear()
{
    if (tail == nullptr) {
        return;
    }

    Node* node = tail->next;
    tail->next = nullptr;

    while (node != nullptr) {
        Node* next = node->next;
        delete node;
        node = next;
    }

    tail = nullptr;
    currentNode = nullptr;
    nodeCount = 0;
}

void CaseList::displayCases(std::ostream& out) const
{
    if (tail == nullptr) {
        out << "No cases.\n";
        return;
    }

    Node* node = tail->next;
    do {
        out << (node == currentNode ? "> " : "  ")
            << node->data.caseId << " | " << node->data.title << " | "
            << node->data.difficulty << " | " << node->data.status << "\n";
        node = node->next;
    } while (node != tail->next);
}

void CaseList::displayChain(std::ostream& out) const
{
    if (tail == nullptr) {
        out << "(empty circular list)\n";
        return;
    }

    Node* node = tail->next;
    do {
        out << "[" << node->data.caseId << "]";
        if (node == currentNode) {
            out << "*";
        }
        out << " -> ";
        node = node->next;
    } while (node != tail->next);

    out << "back to [" << tail->next->data.caseId << "]   (* = current)\n";
}

bool CaseList::checkLinks() const
{
    if (tail == nullptr) {
        return nodeCount == 0 && currentNode == nullptr;
    }

    int counted = 0;
    Node* last = nullptr;
    Node* node = tail->next;
    do {
        if (node == nullptr) {
            return false;
        }
        last = node;
        counted++;
        if (counted > nodeCount) {
            return false;
        }
        node = node->next;
    } while (node != tail->next);

    return counted == nodeCount && last == tail;
}