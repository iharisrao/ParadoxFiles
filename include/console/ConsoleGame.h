#pragma once

#include <string>
#include "core/CaseManager.h"

class ConsoleGame
{
public:
    ConsoleGame();

    ConsoleGame(const ConsoleGame&) = delete;
    ConsoleGame& operator=(const ConsoleGame&) = delete;

    void run(const std::string& dataFolder);

private:
    static std::string readLine(const std::string& prompt);
    static std::string readField(const std::string& label, const std::string& current);
    static int readChoice();
    static bool confirm(const std::string& question);
    static std::string readType(const std::string& current);
    static void printTitle(const std::string& title);
    static void showResult(const Result& result);
    static void showPerson(const Person& person);
    static void showEvidence(const Evidence& item);

    void caseArchives();
    void addCase();
    void updateCase();
    void deleteCase();
    void openCase(const std::string& caseId);
    void showIntroduction() const;

    void investigationRoom();
    void peopleMenu();
    void addPerson();
    void searchPerson() const;
    void updatePerson();
    void deletePerson();

    void evidenceMenu();
    void showCurrentEvidence() const;
    void addEvidence();
    void searchEvidenceById() const;
    void searchEvidenceByTitle() const;
    void updateEvidence();
    void deleteEvidence();
    void showSortedEvidence() const;

    void interviewMenu();
    void showWitnesses() const;
    void showQueue() const;
    void interviewNext();

    void caseFileMenu() const;
    void showTreeNode() const;

    void boardMenu();
    void showBoard() const;
    void linkItems();
    void unlinkItems();
    void exploreBoard(bool depthFirst) const;
    void showConnection() const;
    void showMostConnected() const;

    void undoLastAction();
    bool finalConclusion();
    void showSuspects() const;

    CaseManager manager;
};