#include "core/DataLoader.h"
#include "core/TextUtils.h"

#include <fstream>

namespace
{
    const int MAX_FIELDS = 8;

    void addError(LoadReport& report, const std::string& path, int lineNumber, const std::string& reason)
    {
        report.skipped++;
        report.errors += path + " line " + std::to_string(lineNumber) + ": " + reason + "\n";
    }

    bool readRecord(std::ifstream& file, const std::string& path, int& lineNumber,
        std::string fields[], int expected, LoadReport& report)
    {
        std::string line;
        while (std::getline(file, line)) {
            lineNumber++;

            if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
                line.erase(0, 3);
            }

            std::string clean = TextUtils::trim(line);
            if (clean.empty() || clean[0] == '#') {
                continue;
            }

            if (TextUtils::splitLine(clean, '|', fields, MAX_FIELDS) == expected) {
                return true;
            }
            addError(report, path, lineNumber, "expected " + std::to_string(expected) + " fields");
        }
        return false;
    }
}

LoadReport DataLoader::loadCases(const std::string& path, CaseList& cases)
{
    LoadReport report;
    std::ifstream file(path);
    if (!file) {
        report.errors = "Cannot open " + path + "\n";
        return report;
    }

    std::string fields[MAX_FIELDS];
    int lineNumber = 0;
    while (readRecord(file, path, lineNumber, fields, 7, report)) {
        CaseRecord record;
        record.caseId = fields[0];
        record.title = fields[1];
        record.summary = fields[2];
        record.location = fields[3];
        record.incidentTime = fields[4];
        record.difficulty = fields[5];
        record.status = fields[6].empty() ? "Open" : fields[6];

        if (record.caseId.empty() || record.title.empty()) {
            addError(report, path, lineNumber, "missing case ID or title");
        }
        else if (!cases.addCase(record)) {
            addError(report, path, lineNumber, "duplicate case ID " + record.caseId);
        }
        else {
            report.loaded++;
        }
    }
    return report;
}

LoadReport DataLoader::loadPeople(const std::string& path, const CaseList& cases, PersonList& people)
{
    LoadReport report;
    std::ifstream file(path);
    if (!file) {
        report.errors = "Cannot open " + path + "\n";
        return report;
    }

    std::string fields[MAX_FIELDS];
    int lineNumber = 0;
    while (readRecord(file, path, lineNumber, fields, 7, report)) {
        Person person;
        person.personId = fields[0];
        person.caseId = fields[1];
        person.name = fields[2];
        person.role = fields[3];
        person.type = fields[4];
        person.description = fields[5];
        person.statement = fields[6];

        if (person.personId.empty() || person.name.empty()) {
            addError(report, path, lineNumber, "missing person ID or name");
        }
        else if (!cases.exists(person.caseId)) {
            addError(report, path, lineNumber, "unknown case " + person.caseId);
        }
        else if (person.type != "Suspect" && person.type != "Witness") {
            addError(report, path, lineNumber, "type must be Suspect or Witness");
        }
        else if (!people.addPerson(person)) {
            addError(report, path, lineNumber, "duplicate person ID " + person.personId);
        }
        else {
            report.loaded++;
        }
    }
    return report;
}

LoadReport DataLoader::loadEvidence(const std::string& path, const CaseList& cases, EvidenceList& evidence)
{
    LoadReport report;
    std::ifstream file(path);
    if (!file) {
        report.errors = "Cannot open " + path + "\n";
        return report;
    }

    std::string fields[MAX_FIELDS];
    int lineNumber = 0;
    while (readRecord(file, path, lineNumber, fields, 6, report)) {
        Evidence item;
        item.evidenceId = fields[0];
        item.caseId = fields[1];
        item.title = fields[2];
        item.category = fields[3];
        item.description = fields[4];
        item.foundAt = fields[5];

        if (item.evidenceId.empty() || item.title.empty()) {
            addError(report, path, lineNumber, "missing evidence ID or title");
        }
        else if (!cases.exists(item.caseId)) {
            addError(report, path, lineNumber, "unknown case " + item.caseId);
        }
        else if (!evidence.addEvidence(item)) {
            addError(report, path, lineNumber, "duplicate evidence ID " + item.evidenceId);
        }
        else {
            report.loaded++;
        }
    }
    return report;
}

LoadReport DataLoader::loadSolutions(const std::string& path, const CaseList& cases, const PersonList& people,
    Solution solutions[], int maxCount, int& count)
{
    LoadReport report;
    count = 0;
    std::ifstream file(path);
    if (!file) {
        report.errors = "Cannot open " + path + "\n";
        return report;
    }

    std::string fields[MAX_FIELDS];
    int lineNumber = 0;
    while (readRecord(file, path, lineNumber, fields, 3, report)) {
        Solution solution;
        solution.caseId = fields[0];
        solution.culpritId = fields[1];
        solution.explanation = fields[2];

        bool duplicate = false;
        for (int i = 0; i < count; i++) {
            if (solutions[i].caseId == solution.caseId) {
                duplicate = true;
            }
        }

        if (!cases.exists(solution.caseId)) {
            addError(report, path, lineNumber, "unknown case " + solution.caseId);
        }
        else if (!people.exists(solution.caseId, solution.culpritId)) {
            addError(report, path, lineNumber, "unknown culprit " + solution.culpritId);
        }
        else if (duplicate) {
            addError(report, path, lineNumber, "duplicate solution for " + solution.caseId);
        }
        else if (count >= maxCount) {
            addError(report, path, lineNumber, "too many solutions");
        }
        else {
            solutions[count] = solution;
            count++;
            report.loaded++;
        }
    }
    return report;
}

LoadReport DataLoader::loadConnections(const std::string& path, ClueGraph& graph)
{
    LoadReport report;
    std::ifstream file(path);
    if (!file) {
        report.errors = "Cannot open " + path + "\n";
        return report;
    }

    std::string fields[MAX_FIELDS];
    int lineNumber = 0;
    while (readRecord(file, path, lineNumber, fields, 3, report)) {
        if (!graph.addEdge(fields[0], fields[1], fields[2])) {
            addError(report, path, lineNumber, "unknown ID or duplicate link");
        }
        else {
            report.loaded++;
        }
    }
    return report;
}
