#include <sstream>
#include <string>
#include "TestHelpers.h"
#include "Tests.h"
#include "ds/PersonList.h"

namespace
{
    Person makePerson(const std::string& personId, const std::string& caseId, const std::string& name, const std::string& type)
    {
        Person person;
        person.personId = personId;
        person.caseId = caseId;
        person.name = name;
        person.type = type;
        return person;
    }
}

void runPersonListTests()
{
    TestHelpers::section("PersonList (Singly Linked List)");
}