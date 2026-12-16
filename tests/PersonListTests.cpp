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

    PersonList list;
    Person person;

    TestHelpers::check(list.isEmpty() && list.count() == 0 && list.checkLinks(), "new list is empty");
    TestHelpers::check(!list.deletePerson("C001", "P001"), "delete on an empty list fails");
    TestHelpers::check(!list.searchPerson("C001", "P001", person), "search on an empty list fails");

    list.addPerson(makePerson("P001", "C001", "James Carter", "Suspect"));
    TestHelpers::check(list.count() == 1 && list.checkLinks(), "one node: head and tail are the same node");

    list.addPerson(makePerson("P002", "C001", "Emily Blackwood", "Suspect"));
    list.addPerson(makePerson("P001", "C002", "Victor Lane", "Suspect"));
    list.addPerson(makePerson("P003", "C001", "Robert Hayes", "Suspect"));
    list.addPerson(makePerson("P004", "C001", "Martha Quinn", "Witness"));
    TestHelpers::check(list.count() == 5 && list.count("C001") == 4 && list.count("C002") == 1,
        "count for the whole list and for one case");
    TestHelpers::check(!list.addPerson(makePerson("P002", "C001", "Copy", "Suspect")),
        "duplicate ID in the same case is rejected");
    TestHelpers::check(list.addPerson(makePerson("P002", "C002", "Olivia Grant", "Suspect")),
        "the same ID in another case is allowed");
    TestHelpers::check(list.checkLinks(), "tail points to the last node after adding");

    TestHelpers::check(list.searchPerson("C001", "P003", person) && person.name == "Robert Hayes",
        "search finds a person");
    TestHelpers::check(!list.searchPerson("C001", "P999", person), "search for a missing ID fails");
    TestHelpers::check(!list.searchPerson("C003", "P001", person), "search in the wrong case fails");

    Person changed = makePerson("P999", "C009", "James C.", "Witness");
    TestHelpers::check(list.updatePerson("C001", "P001", changed), "update an existing person");
    TestHelpers::check(list.searchPerson("C001", "P001", person) && person.name == "James C."
        && person.personId == "P001" && person.caseId == "C001", "update keeps the original ID and case");
    TestHelpers::check(!list.updatePerson("C001", "P999", changed), "update of a missing person fails");

    TestHelpers::check(list.indexOf("C001", "P003") == 2, "indexOf counts only people of the same case");
    TestHelpers::check(list.getAt("C001", 3, person) && person.personId == "P004", "getAt returns the right person");
    TestHelpers::check(!list.getAt("C001", 4, person) && !list.getAt("C001", -1, person),
        "getAt outside the range fails");

    std::ostringstream shown;
    list.displayPeople("C001", shown);
    TestHelpers::check(shown.str().find("James C.") != std::string::npos && shown.str().find("Victor") == std::string::npos,
        "displayPeople shows only the chosen case");
    std::ostringstream empty;
    list.displayPeople("C009", empty);
    TestHelpers::check(empty.str() == "No people in this case.\n", "displayPeople says when a case has no people");
    std::ostringstream chain;
    list.displayChain(chain);
    TestHelpers::check(chain.str().find("HEAD -> [P001|C001] -> [P002|C001]") == 0
        && chain.str().find("(tail = P002)") != std::string::npos, "displayChain shows the nodes from head to tail");

    TestHelpers::check(list.deletePerson("C001", "P001") && list.checkLinks()
        && list.getAt("C001", 0, person) && person.personId == "P002", "delete the head node");
    TestHelpers::check(list.deletePerson("C001", "P003") && list.checkLinks() && list.count("C001") == 2,
        "delete a middle node");
    TestHelpers::check(list.deletePerson("C002", "P002") && list.checkLinks(), "delete the tail node");
    list.addPerson(makePerson("P005", "C001", "Oscar Bell", "Witness"));
    TestHelpers::check(list.getAt("C001", 2, person) && person.personId == "P005" && list.checkLinks(),
        "adding after a tail delete links to the new tail");
    TestHelpers::check(!list.deletePerson("C001", "P999"), "delete of a missing person fails");

    TestHelpers::check(list.insertAt(0, makePerson("P001", "C001", "James Carter", "Suspect"))
        && list.indexOf("C001", "P001") == 0, "insertAt 0 puts a person at the head");
    TestHelpers::check(list.insertAt(1, makePerson("P006", "C001", "Leo Marsh", "Witness"))
        && list.indexOf("C001", "P006") == 1, "insertAt puts a person in the middle of the case");
    TestHelpers::check(list.insertAt(99, makePerson("P007", "C001", "Ava Stone", "Witness"))
        && list.indexOf("C001", "P007") == list.count("C001") - 1, "insertAt past the end adds the person at the tail");
    TestHelpers::check(!list.insertAt(-1, makePerson("P008", "C001", "X", "Suspect")), "insertAt a negative position fails");
    TestHelpers::check(!list.insertAt(0, makePerson("P006", "C001", "X", "Suspect")), "insertAt a duplicate ID fails");
    TestHelpers::check(list.checkLinks(), "links are correct after insertAt");

    int caseOnePeople = list.count("C001");
    TestHelpers::check(list.removeByCase("C001") == caseOnePeople && list.count("C001") == 0 && list.count() == 1,
        "removeByCase deletes every person of one case");
    TestHelpers::check(list.checkLinks(), "links are correct after removeByCase");
    TestHelpers::check(list.removeByCase("C002") == 1 && list.isEmpty() && list.checkLinks(),
        "removing the last person empties the list");

    list.addPerson(makePerson("P001", "C001", "James Carter", "Suspect"));
    list.addPerson(makePerson("P002", "C001", "Emily Blackwood", "Suspect"));
    list.clear();
    TestHelpers::check(list.isEmpty() && list.count() == 0 && list.checkLinks(), "clear frees every node");
}
