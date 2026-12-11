#pragma once
#include <ostream>
#include <string>
#include "models/Person.h"

class PersonList
{
public:
    PersonList();
    ~PersonList();
    PersonList(const PersonList&) = delete;
    PersonList& operator=(const PersonList&) = delete;

    bool addPerson(const Person& person);
    bool deletePerson(const std::string& caseId, const std::string& personId);
    bool searchPerson(const std::string& caseId, const std::string& personId, Person& result) const;
    bool updatePerson(const std::string& caseId, const std::string& personId, const Person& updated);
    bool exists(const std::string& caseId, const std::string& personId) const;
    int indexOf(const std::string& caseId, const std::string& personId) const;
    bool insertAt(int position, const Person& person);
    int removeByCase(const std::string& caseId);
    int count() const;
    int count(const std::string& caseId) const;
    bool getAt(const std::string& caseId, int index, Person& result) const;
    bool isEmpty() const;
    void clear();
    void displayPeople(const std::string& caseId, std::ostream& out) const;
    void displayChain(std::ostream& out) const;
    bool checkLinks() const;

private:
    struct Node
    {
        Person data;
        Node* next;
    };

    Node* findNode(const std::string& caseId, const std::string& personId) const;
    Node* head;
    Node* tail;
    int nodeCount;
};