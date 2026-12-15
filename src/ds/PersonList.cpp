#include "ds/PersonList.h"

PersonList::PersonList()
    : head(nullptr), tail(nullptr), nodeCount(0)
{
}

PersonList::~PersonList()
{
    clear();
}

PersonList::Node* PersonList::findNode(const std::string& caseId, const std::string& personId) const
{
    Node* current = head;
    while (current != nullptr) {
        if (current->data.caseId == caseId && current->data.personId == personId) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

bool PersonList::addPerson(const Person& person)
{
    if (exists(person.caseId, person.personId)) {
        return false;
    }

    Node* newNode = new Node;
    newNode->data = person;
    newNode->next = nullptr;

    if (head == nullptr) {
        head = newNode;
        tail = newNode;
    }
    else {
        tail->next = newNode;
        tail = newNode;
    }
    nodeCount++;
    return true;
}

bool PersonList::deletePerson(const std::string& caseId, const std::string& personId)
{
    Node* previous = nullptr;
    Node* current = head;

    while (current != nullptr) {
        if (current->data.caseId == caseId && current->data.personId == personId) {
            break;
        }
        previous = current;
        current = current->next;
    }

    if (current == nullptr) {
        return false;
    }

    if (previous == nullptr) {
        head = current->next;
    }
    else {
        previous->next = current->next;
    }

    if (current == tail) {
        tail = previous;
    }

    delete current;
    nodeCount--;
    return true;
}

bool PersonList::searchPerson(const std::string& caseId, const std::string& personId, Person& result) const
{
    Node* node = findNode(caseId, personId);
    if (node == nullptr) {
        return false;
    }
    result = node->data;
    return true;
}

bool PersonList::updatePerson(const std::string& caseId, const std::string& personId, const Person& updated)
{
    Node* node = findNode(caseId, personId);
    if (node == nullptr) {
        return false;
    }
    node->data = updated;
    node->data.caseId = caseId;
    node->data.personId = personId;
    return true;
}

bool PersonList::exists(const std::string& caseId, const std::string& personId) const
{
    return findNode(caseId, personId) != nullptr;
}

int PersonList::indexOf(const std::string& caseId, const std::string& personId) const
{
    int index = 0;
    Node* current = head;
    while (current != nullptr) {
        if (current->data.caseId == caseId) {
            if (current->data.personId == personId) {
                return index;
            }
            index++;
        }
        current = current->next;
    }
    return -1;
}

bool PersonList::insertAt(int position, const Person& person)
{
    if (position < 0 || exists(person.caseId, person.personId)) {
        return false;
    }

    Node* previous = nullptr;
    Node* current = head;
    int index = 0;

    while (current != nullptr) {
        if (current->data.caseId == person.caseId) {
            if (index == position) {
                break;
            }
            index++;
        }
        previous = current;
        current = current->next;
    }

    if (current == nullptr) {
        return addPerson(person);
    }

    Node* newNode = new Node;
    newNode->data = person;
    newNode->next = current;

    if (previous == nullptr) {
        head = newNode;
    }
    else {
        previous->next = newNode;
    }
    nodeCount++;
    return true;
}

int PersonList::removeByCase(const std::string& caseId)
{
    int removed = 0;
    Node* previous = nullptr;
    Node* current = head;

    while (current != nullptr) {
        if (current->data.caseId == caseId) {
            Node* toDelete = current;
            current = current->next;

            if (previous == nullptr) {
                head = current;
            }
            else {
                previous->next = current;
            }

            if (toDelete == tail) {
                tail = previous;
            }

            delete toDelete;
            nodeCount--;
            removed++;
        }
        else {
            previous = current;
            current = current->next;
        }
    }
    return removed;
}

int PersonList::count() const
{
    return nodeCount;
}

int PersonList::count(const std::string& caseId) const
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

bool PersonList::getAt(const std::string& caseId, int index, Person& result) const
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

bool PersonList::isEmpty() const
{
    return head == nullptr;
}

void PersonList::clear()
{
    while (head != nullptr) {
        Node* next = head->next;
        delete head;
        head = next;
    }
    tail = nullptr;
    nodeCount = 0;
}

void PersonList::displayPeople(const std::string& caseId, std::ostream& out) const
{
    int shown = 0;
    Node* current = head;
    while (current != nullptr) {
        if (current->data.caseId == caseId) {
            const Person& p = current->data;
            out << p.personId << " | " << p.name << " | " << p.role << " | " << p.type << "\n";
            shown++;
        }
        current = current->next;
    }
    if (shown == 0) {
        out << "No people in this case.\n";
    }
}

void PersonList::displayChain(std::ostream& out) const
{
    out << "HEAD -> ";
    Node* current = head;
    while (current != nullptr) {
        out << "[" << current->data.personId << "|" << current->data.caseId << "] -> ";
        current = current->next;
    }
    out << "NULL";
    if (tail != nullptr) {
        out << "   (tail = " << tail->data.personId << ")";
    }
    out << "\n";
}

bool PersonList::checkLinks() const
{
    if (head == nullptr) {
        return tail == nullptr && nodeCount == 0;
    }

    int counted = 0;
    Node* last = nullptr;
    Node* current = head;
    while (current != nullptr) {
        last = current;
        counted++;
        if (counted > nodeCount) {
            return false;
        }
        current = current->next;
    }

    return last == tail && counted == nodeCount;
}