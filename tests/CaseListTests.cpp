#include <sstream>
#include <string>
#include "TestHelpers.h"
#include "Tests.h"
#include "ds/CaseList.h"

namespace
{
    CaseRecord makeCase(const std::string& caseId, const std::string& title)
    {
        CaseRecord record;
        record.caseId = caseId;
        record.title = title;
        record.difficulty = "Easy";
        return record;
    }

    std::string currentId(const CaseList& list)
    {
        CaseRecord record;
        if (!list.current(record)) {
            return "none";
        }
        return record.caseId;
    }

    std::string chainOf(const CaseList& list)
    {
        std::ostringstream out;
        list.displayChain(out);
        return out.str();
    }
}

void runCaseListTests()
{
    TestHelpers::section("CaseList (Circular Linked List)");

    CaseList list;
    CaseRecord record;

    TestHelpers::check(list.isEmpty() && list.count() == 0 && list.checkLinks(), "new list is empty");
    TestHelpers::check(currentId(list) == "none" && !list.nextCase(), "no current case and no Next Case on an empty list");
    TestHelpers::check(!list.deleteCase("C001") && !list.getAt(0, record), "delete and getAt on an empty list fail");
    std::ostringstream noCases;
    list.displayCases(noCases);
    TestHelpers::check(noCases.str() == "No cases.\n", "displayCases says when there are no cases");

    list.addCase(makeCase("C001", "The Vanishing Heirloom"));
    TestHelpers::check(list.count() == 1 && list.checkLinks() && currentId(list) == "C001",
        "the first case becomes the current case");
    TestHelpers::check(list.nextCase() && currentId(list) == "C001", "one node points to itself");

    list.addCase(makeCase("C002", "The Last Broadcast"));
    list.addCase(makeCase("C003", "The Museum Switch"));
    TestHelpers::check(list.count() == 3 && list.checkLinks() && currentId(list) == "C001",
        "adding cases keeps the current case");
    TestHelpers::check(!list.addCase(makeCase("C002", "Copy")), "duplicate case ID is rejected");
    TestHelpers::check(chainOf(list).find("[C001]* -> [C002] -> [C003] -> back to [C001]") == 0,
        "the last node links back to the first node");

    TestHelpers::check(list.nextCase() && currentId(list) == "C002", "Next Case moves forward");
    list.nextCase();
    TestHelpers::check(list.nextCase() && currentId(list) == "C001", "Next Case wraps from the last case to the first");
    for (int i = 0; i < 7; i++) {
        list.nextCase();
    }
    TestHelpers::check(currentId(list) == "C002", "seven Next Case steps on three cases never loop forever");

    TestHelpers::check(list.getAt(0, record) && record.caseId == "C001", "getAt 0 gives the first case");
    TestHelpers::check(list.getAt(2, record) && record.caseId == "C003", "getAt 2 gives the last case");
    TestHelpers::check(!list.getAt(3, record) && !list.getAt(-1, record), "getAt outside the range fails");

    TestHelpers::check(list.searchCase("C003", record) && record.title == "The Museum Switch", "search finds a case");
    TestHelpers::check(!list.searchCase("C999", record), "search for a missing case fails");
    CaseRecord changed = makeCase("C999", "The Museum Switch");
    changed.status = "Solved";
    TestHelpers::check(list.updateCase("C003", changed) && list.searchCase("C003", record)
        && record.status == "Solved" && record.caseId == "C003", "update keeps the original case ID");
    TestHelpers::check(!list.updateCase("C999", changed), "update of a missing case fails");

    TestHelpers::check(list.moveTo("C003") && currentId(list) == "C003", "moveTo selects a case");
    TestHelpers::check(!list.moveTo("C999") && currentId(list) == "C003", "moveTo a missing case keeps the current case");

    TestHelpers::check(list.deleteCase("C003") && currentId(list) == "C001" && list.checkLinks(),
        "deleting the current tail case moves the current case to the next one");
    TestHelpers::check(chainOf(list).find("[C001]* -> [C002] -> back to [C001]") == 0,
        "the new tail links back to the head");
    TestHelpers::check(list.deleteCase("C001") && currentId(list) == "C002" && list.checkLinks(),
        "delete the head case");
    TestHelpers::check(chainOf(list).find("[C002]* -> back to [C002]") == 0, "a single remaining node points to itself");
    TestHelpers::check(!list.deleteCase("C999"), "delete of a missing case fails");

    list.addCase(makeCase("C004", "Extra Case"));
    list.moveTo("C004");
    list.resetToFirst();
    TestHelpers::check(currentId(list) == "C002", "resetToFirst selects the head case");

    TestHelpers::check(list.deleteCase("C004") && list.deleteCase("C002") && list.isEmpty()
        && currentId(list) == "none" && list.checkLinks(), "deleting the only node empties the list");

    list.addCase(makeCase("C001", "The Vanishing Heirloom"));
    list.addCase(makeCase("C002", "The Last Broadcast"));
    list.addCase(makeCase("C003", "The Museum Switch"));
    list.clear();
    TestHelpers::check(list.isEmpty() && list.count() == 0 && list.checkLinks(), "clear frees every node");
}
