#include "ds/EvidenceList.h"

EvidenceList::EvidenceList()
    : head(nullptr), tail(nullptr), cursor(nullptr), nodeCount(0)
{
}

EvidenceList::~EvidenceList()
{
    clear();
}

EvidenceList::Node* EvidenceList::findNode(const std::string& caseId, const std::string& evidenceId) const
{
    Node* current = head;
    while (current != nullptr) {
        if (current->data.caseId == caseId && current->data.evidenceId == evidenceId) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

EvidenceList::Node* EvidenceList::nextInCase(Node* node, const std::string& caseId) const
{
    Node* current = node->next;
    while (current != nullptr && current->data.caseId != caseId) {
        current = current->next;
    }
    return current;
}

EvidenceList::Node* EvidenceList::previousInCase(Node* node, const std::string& caseId) const
{
    Node* current = node->prev;
    while (current != nullptr && current->data.caseId != caseId) {
        current = current->prev;
    }
    return current;
}

void EvidenceList::unlink(Node* node)
{
    if (node->prev == nullptr) {
        head = node->next;
    }
    else {
        node->prev->next = node->next;
    }

    if (node->next == nullptr) {
        tail = node->prev;
    }
    else {
        node->next->prev = node->prev;
    }
}

bool EvidenceList::addEvidence(const Evidence& evidence)
{
    if (exists(evidence.caseId, evidence.evidenceId)) {
        return false;
    }

    Node* newNode = new Node;
    newNode->data = evidence;
    newNode->prev = tail;
    newNode->next = nullptr;

    if (tail == nullptr) {
        head = newNode;
    }
    else {
        tail->next = newNode;
    }
    tail = newNode;
    nodeCount++;
    return true;
}

bool EvidenceList::deleteEvidence(const std::string& caseId, const std::string& evidenceId)
{
    Node* node = findNode(caseId, evidenceId);
    if (node == nullptr) {
        return false;
    }

    if (cursor == node) {
        Node* after = nextInCase(node, caseId);
        if (after != nullptr) {
            cursor = after;
        }
        else {
            cursor = previousInCase(node, caseId);
        }
    }

    unlink(node);
    delete node;
    nodeCount--;
    return true;
}

bool EvidenceList::searchEvidence(const std::string& caseId, const std::string& evidenceId, Evidence& result) const
{
    Node* node = findNode(caseId, evidenceId);
    if (node == nullptr) {
        return false;
    }
    result = node->data;
    return true;
}

bool EvidenceList::updateEvidence(const std::string& caseId, const std::string& evidenceId, const Evidence& updated)
{
    Node* node = findNode(caseId, evidenceId);
    if (node == nullptr) {
        return false;
    }
    node->data = updated;
    node->data.caseId = caseId;
    node->data.evidenceId = evidenceId;
    return true;
}

bool EvidenceList::exists(const std::string& caseId, const std::string& evidenceId) const
{
    return findNode(caseId, evidenceId) != nullptr;
}

int EvidenceList::indexOf(const std::string& caseId, const std::string& evidenceId) const
{
    int index = 0;
    Node* current = head;
    while (current != nullptr) {
        if (current->data.caseId == caseId) {
            if (current->data.evidenceId == evidenceId) {
                return index;
            }
            index++;
        }
        current = current->next;
    }
    return -1;
}

bool EvidenceList::insertAt(int position, const Evidence& evidence)
{
    if (position < 0 || exists(evidence.caseId, evidence.evidenceId)) {
        return false;
    }

    Node* current = head;
    int index = 0;
    while (current != nullptr) {
        if (current->data.caseId == evidence.caseId) {
            if (index == position) {
                break;
            }
            index++;
        }
        current = current->next;
    }

    if (current == nullptr) {
        return addEvidence(evidence);
    }

    Node* newNode = new Node;
    newNode->data = evidence;
    newNode->prev = current->prev;
    newNode->next = current;

    if (current->prev == nullptr) {
        head = newNode;
    }
    else {
        current->prev->next = newNode;
    }
    current->prev = newNode;
    nodeCount++;
    return true;
}

int EvidenceList::removeByCase(const std::string& caseId)
{
    int removed = 0;
    Node* current = head;

    while (current != nullptr) {
        Node* following = current->next;
        if (current->data.caseId == caseId) {
            if (cursor == current) {
                cursor = nullptr;
            }
            unlink(current);
            delete current;
            nodeCount--;
            removed++;
        }
        current = following;
    }
    return removed;
}

int EvidenceList::count() const
{
    return nodeCount;
}

int EvidenceList::count(const std::string& caseId) const
{
    int total = 0;
    Node* current = head;
    while (current != nullptr) {
        if (current->data.caseId == caseId) {
            total++;
        }
        current = current->next;
    }
    return total;
}

bool EvidenceList::getAt(const std::string& caseId, int index, Evidence& result) const
{
    if (index < 0) {
        return false;
    }

    int position = 0;
    Node* current = head;
    while (current != nullptr) {
        if (current->data.caseId == caseId) {
            if (position == index) {
                result = current->data;
                return true;
            }
            position++;
        }
        current = current->next;
    }
    return false;
}

bool EvidenceList::isEmpty() const
{
    return head == nullptr;
}

void EvidenceList::clear()
{
    while (head != nullptr) {
        Node* following = head->next;
        delete head;
        head = following;
    }
    tail = nullptr;
    cursor = nullptr;
    nodeCount = 0;
}

bool EvidenceList::first(const std::string& caseId)
{
    Node* current = head;
    while (current != nullptr && current->data.caseId != caseId) {
        current = current->next;
    }
    cursor = current;
    return cursor != nullptr;
}

bool EvidenceList::next(const std::string& caseId)
{
    if (cursor == nullptr || cursor->data.caseId != caseId) {
        return false;
    }
    Node* after = nextInCase(cursor, caseId);
    if (after == nullptr) {
        return false;
    }
    cursor = after;
    return true;
}

bool EvidenceList::previous(const std::string& caseId)
{
    if (cursor == nullptr || cursor->data.caseId != caseId) {
        return false;
    }
    Node* before = previousInCase(cursor, caseId);
    if (before == nullptr) {
        return false;
    }
    cursor = before;
    return true;
}

bool EvidenceList::hasNext(const std::string& caseId) const
{
    if (cursor == nullptr || cursor->data.caseId != caseId) {
        return false;
    }
    return nextInCase(cursor, caseId) != nullptr;
}

bool EvidenceList::hasPrevious(const std::string& caseId) const
{
    if (cursor == nullptr || cursor->data.caseId != caseId) {
        return false;
    }
    return previousInCase(cursor, caseId) != nullptr;
}

bool EvidenceList::current(Evidence& result) const
{
    if (cursor == nullptr) {
        return false;
    }
    result = cursor->data;
    return true;
}

bool EvidenceList::moveTo(const std::string& caseId, const std::string& evidenceId)
{
    Node* node = findNode(caseId, evidenceId);
    if (node == nullptr) {
        return false;
    }
    cursor = node;
    return true;
}

int EvidenceList::cursorIndex(const std::string& caseId) const
{
    if (cursor == nullptr || cursor->data.caseId != caseId) {
        return -1;
    }
    return indexOf(caseId, cursor->data.evidenceId);
}

void EvidenceList::displayForward(const std::string& caseId, std::ostream& out) const
{
    int shown = 0;
    Node* current = head;
    while (current != nullptr) {
        if (current->data.caseId == caseId) {
            out << current->data.evidenceId << " | " << current->data.title << " | " << current->data.category << "\n";
            shown++;
        }
        current = current->next;
    }
    if (shown == 0) {
        out << "No evidence in this case.\n";
    }
}

void EvidenceList::displayBackward(const std::string& caseId, std::ostream& out) const
{
    int shown = 0;
    Node* current = tail;
    while (current != nullptr) {
        if (current->data.caseId == caseId) {
            out << current->data.evidenceId << " | " << current->data.title << " | " << current->data.category << "\n";
            shown++;
        }
        current = current->prev;
    }
    if (shown == 0) {
        out << "No evidence in this case.\n";
    }
}

void EvidenceList::displayChain(std::ostream& out) const
{
    out << "NULL <- ";
    Node* current = head;
    while (current != nullptr) {
        out << "[" << current->data.evidenceId << "|" << current->data.caseId << "]";
        if (current == cursor) {
            out << "*";
        }
        if (current->next != nullptr) {
            out << " <-> ";
        }
        current = current->next;
    }
    out << " -> NULL   (* = cursor)\n";
}

bool EvidenceList::checkLinks() const
{
    if (head == nullptr) {
        return tail == nullptr && cursor == nullptr && nodeCount == 0;
    }
    if (head->prev != nullptr || tail->next != nullptr) {
        return false;
    }

    int counted = 0;
    bool cursorFound = (cursor == nullptr);
    Node* last = nullptr;
    Node* current = head;
    while (current != nullptr) {
        if (current->next != nullptr && current->next->prev != current) {
            return false;
        }
        if (current == cursor) {
            cursorFound = true;
        }
        last = current;
        counted++;
        if (counted > nodeCount) {
            return false;
        }
        current = current->next;
    }

    return last == tail && counted == nodeCount && cursorFound;
}
