#pragma once

enum class ScreenId
{
    MainMenu,
    CaseArchives,
    CaseIntro,
    CharacterIntro,
    InvestigationRoom,
    People,
    Evidence,
    Interviews,
    CaseFileTree,
    Board,
    Conclusion,
    Result,
    Count
};

const int SCREEN_COUNT = static_cast<int>(ScreenId::Count);
