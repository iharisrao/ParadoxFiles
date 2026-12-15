#pragma once

#include <string>
#include "Person.h"
#include "Evidence.h"

const int MAX_SAVED_LINKS = 20;

enum class ActionType
{
    AddPerson,
    DeletePerson,
    UpdatePerson,
    AddEvidence,
    DeleteEvidence,
    UpdateEvidence,
    AddLink,
    RemoveLink
};

struct Action
{
    ActionType type = ActionType::AddPerson;
    std::string caseId;
    std::string label;

    Person oldPerson;
    Person newPerson;
    Evidence oldEvidence;
    Evidence newEvidence;
    int position = -1;

    std::string linkFrom;
    std::string linkTo;

    std::string savedLinks[MAX_SAVED_LINKS];
    int savedLinkCount = 0;
};