#include <sstream>
#include <string>
#include "TestHelpers.h"
#include "Tests.h"
#include "ds/EvidenceList.h"

namespace
{
    Evidence makeEvidence(const std::string& evidenceId, const std::string& caseId, const std::string& title)
    {
        Evidence item;
        item.evidenceId = evidenceId;
        item.caseId = caseId;
        item.title = title;
        item.category = "Physical";
        return item;
    }

    std::string cursorId(const EvidenceList& list)
    {
        Evidence item;
        if (!list.current(item)) {
            return "none";
        }
        return item.evidenceId;
    }
}

void runEvidenceListTests()
{
    TestHelpers::section("EvidenceList (Doubly Linked List)");

    EvidenceList list;
    Evidence item;

    TestHelpers::check(list.isEmpty() && list.count() == 0, "new list is empty");
    TestHelpers::check(list.checkLinks(), "empty list: head, tail and cursor are null");
    TestHelpers::check(!list.deleteEvidence("C001", "E001"), "delete on an empty list fails");
    TestHelpers::check(!list.first("C001") && !list.next("C001") && !list.previous("C001"),
        "navigation on an empty list fails");

    list.addEvidence(makeEvidence("E001", "C001", "Broken Cabinet Lock"));
    TestHelpers::check(list.count() == 1 && list.checkLinks(), "one node: head and tail are the same node");

    list.addEvidence(makeEvidence("E002", "C001", "Muddy Footprints"));
    list.addEvidence(makeEvidence("E001", "C002", "Interrupted Recording"));
    list.addEvidence(makeEvidence("E003", "C001", "Spare Key Record"));
    list.addEvidence(makeEvidence("E004", "C001", "Security Log"));
    TestHelpers::check(list.count() == 5 && list.count("C001") == 4 && list.count("C002") == 1,
        "count for the whole list and for one case");
    TestHelpers::check(!list.addEvidence(makeEvidence("E002", "C001", "Copy")),
        "duplicate ID in the same case is rejected");
    TestHelpers::check(list.addEvidence(makeEvidence("E002", "C002", "Access Card Log")),
        "the same ID in another case is allowed");
    TestHelpers::check(list.checkLinks(), "prev and next links are correct after adding");

    TestHelpers::check(list.searchEvidence("C001", "E003", item) && item.title == "Spare Key Record",
        "search finds a record");
    TestHelpers::check(!list.searchEvidence("C001", "E999", item), "search for a missing ID fails");
    TestHelpers::check(!list.searchEvidence("C003", "E001", item), "search in the wrong case fails");

    Evidence changed = makeEvidence("E999", "C009", "Camera Log");
    TestHelpers::check(list.updateEvidence("C001", "E004", changed), "update an existing record");
    TestHelpers::check(list.searchEvidence("C001", "E004", item) && item.title == "Camera Log"
        && item.evidenceId == "E004" && item.caseId == "C001", "update keeps the original ID and case");
    TestHelpers::check(!list.updateEvidence("C001", "E999", changed), "update of a missing record fails");

    TestHelpers::check(list.indexOf("C001", "E003") == 2, "indexOf counts only records of the same case");
    TestHelpers::check(list.getAt("C001", 3, item) && item.evidenceId == "E004", "getAt returns the right record");
    TestHelpers::check(!list.getAt("C001", 4, item) && !list.getAt("C001", -1, item),
        "getAt outside the range fails");

    std::ostringstream forward;
    list.displayForward("C001", forward);
    TestHelpers::check(forward.str().find("E001") < forward.str().find("E004"), "displayForward goes from head to tail");
    std::ostringstream backward;
    list.displayBackward("C001", backward);
    TestHelpers::check(backward.str().find("E004") < backward.str().find("E001"), "displayBackward goes from tail to head");

    TestHelpers::check(list.first("C001") && cursorId(list) == "E001", "first moves the cursor to the first record");
    TestHelpers::check(!list.hasPrevious("C001") && list.hasNext("C001"), "at the first record: no previous, has next");
    TestHelpers::check(list.next("C001") && cursorId(list) == "E002", "next moves forward");
    TestHelpers::check(list.next("C001") && cursorId(list) == "E003", "next skips records of other cases");
    TestHelpers::check(list.previous("C001") && cursorId(list) == "E002", "previous moves back and skips other cases");
    list.next("C001");
    list.next("C001");
    TestHelpers::check(!list.next("C001") && cursorId(list) == "E004", "next at the last record fails and keeps the cursor");
    TestHelpers::check(!list.hasNext("C001") && list.hasPrevious("C001"), "at the last record: has previous, no next");
    TestHelpers::check(list.cursorIndex("C001") == 3, "cursorIndex gives the position inside the case");

    TestHelpers::check(list.deleteEvidence("C001", "E004") && cursorId(list) == "E003",
        "deleting the cursor record moves the cursor back when there is no next record");
    list.moveTo("C001", "E002");
    TestHelpers::check(list.deleteEvidence("C001", "E002") && cursorId(list) == "E003",
        "deleting the cursor record moves the cursor to the next record");
    TestHelpers::check(list.checkLinks(), "links are correct after deleting from the middle and the tail of a case");

    TestHelpers::check(list.deleteEvidence("C001", "E001") && list.checkLinks(), "delete the head node");
    TestHelpers::check(list.deleteEvidence("C001", "E003") && list.checkLinks() && !list.current(item),
        "delete a middle node: the cursor becomes empty when the case has no records left");
    TestHelpers::check(list.deleteEvidence("C002", "E002") && list.checkLinks(), "delete the tail node");
    TestHelpers::check(list.deleteEvidence("C002", "E001") && list.isEmpty() && list.checkLinks(),
        "deleting the only node empties the list");

    list.addEvidence(makeEvidence("E001", "C001", "Broken Cabinet Lock"));
    list.addEvidence(makeEvidence("E001", "C002", "Interrupted Recording"));
    list.addEvidence(makeEvidence("E002", "C001", "Muddy Footprints"));
    TestHelpers::check(list.insertAt(1, makeEvidence("E009", "C001", "Glove")) && list.indexOf("C001", "E009") == 1,
        "insertAt puts a record in the middle of its case");
    TestHelpers::check(list.insertAt(0, makeEvidence("E010", "C001", "Torn Ticket")) && list.indexOf("C001", "E010") == 0,
        "insertAt 0 puts a record at the head");
    TestHelpers::check(list.insertAt(99, makeEvidence("E011", "C001", "Old Letter")) && list.indexOf("C001", "E011") == 4,
        "insertAt past the end adds the record at the tail");
    TestHelpers::check(!list.insertAt(-1, makeEvidence("E012", "C001", "X")), "insertAt a negative position fails");
    TestHelpers::check(!list.insertAt(0, makeEvidence("E009", "C001", "X")), "insertAt a duplicate ID fails");
    TestHelpers::check(list.checkLinks() && list.count() == 6, "links are correct after insertAt");

    TestHelpers::check(list.removeByCase("C001") == 5 && list.count() == 1 && list.count("C001") == 0,
        "removeByCase deletes every record of one case");
    TestHelpers::check(list.checkLinks(), "links are correct after removeByCase");

    list.clear();
    TestHelpers::check(list.isEmpty() && list.count() == 0 && list.checkLinks(), "clear frees every node");
}