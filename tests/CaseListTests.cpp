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
}