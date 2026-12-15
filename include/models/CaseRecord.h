#pragma once
#include <string>

struct CaseRecord
{
    std::string caseId;
    std::string title;
    std::string summary;
    std::string location;
    std::string incidentTime;
    std::string difficulty;
    std::string status = "Open";
};