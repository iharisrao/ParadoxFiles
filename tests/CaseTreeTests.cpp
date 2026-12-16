#include <sstream>
#include <string>
#include "TestHelpers.h"
#include "Tests.h"
#include "ds/CaseTree.h"

void runCaseTreeTests()
{
    TestHelpers::section("CaseTree (General Tree)");

    CaseTree tree;
    TreeNodeInfo info;

    TestHelpers::check(tree.isEmpty() && tree.count() == 0 && tree.height() == -1, "new tree is empty with height -1");
    TestHelpers::check(tree.preorder().empty() && tree.levelOrder().empty(), "traversals of an empty tree are empty");
    TestHelpers::check(!tree.getInfo("P001", info) && !tree.removeRecord("P001"), "search and delete on an empty tree fail");
    TestHelpers::check(!tree.addPerson("P001", "James Carter", "Suspect"), "a record cannot be added before the case root");

    tree.setCase("C001", "The Vanishing Heirloom");
    TestHelpers::check(tree.count() == 5 && tree.height() == 2, "setCase builds the root, People, Suspects, Witnesses and Evidence");

    tree.addPerson("P001", "James Carter", "Suspect");
    tree.addPerson("P002", "Emily Blackwood", "Suspect");
    tree.addPerson("P004", "Martha Quinn", "Witness");
    TestHelpers::check(!tree.addPerson("P009", "Nobody", "Bystander"), "a person needs the type Suspect or Witness");
    TestHelpers::check(!tree.addPerson("P001", "Copy", "Suspect"), "a duplicate ID is rejected");

    tree.addEvidence("E001", "Broken Cabinet Lock", "Physical");
    tree.addEvidence("E003", "Spare Key Record", "Document");
    tree.addEvidence("E002", "Muddy Footprints", "Physical");
    tree.addEvidence("E009", "Old Note", "");
    TestHelpers::check(tree.count() == 15 && tree.height() == 3, "category groups are created only when needed");
    TestHelpers::check(tree.contains("C001-CAT-Other"), "evidence without a category goes under Other");

    TestHelpers::check(tree.getInfo("P002", info) && info.parentLabel == "Suspects" && info.level == 3
        && info.childCount == 0, "a record knows its parent, level and children");
    TestHelpers::check(info.path == "C001 The Vanishing Heirloom > People > Suspects > Emily Blackwood",
        "the path goes from the root to the record");
    TestHelpers::check(tree.getInfo("C001-EVIDENCE", info) && info.childCount == 3, "Evidence has three category children");
    TestHelpers::check(tree.getInfo("C001", info) && info.parentId.empty() && info.level == 0, "the root has no parent");

    TestHelpers::check(tree.preorder() == "C001 The Vanishing Heirloom, People, Suspects, James Carter, Emily Blackwood, "
        "Witnesses, Martha Quinn, Evidence, Physical, Broken Cabinet Lock, Muddy Footprints, Document, Spare Key Record, "
        "Other, Old Note", "pre-order visits a parent before its children");
    TestHelpers::check(tree.postorder() == "James Carter, Emily Blackwood, Suspects, Martha Quinn, Witnesses, People, "
        "Broken Cabinet Lock, Muddy Footprints, Physical, Spare Key Record, Document, Old Note, Other, Evidence, "
        "C001 The Vanishing Heirloom", "post-order visits the children before the parent");
    TestHelpers::check(tree.levelOrder() == "C001 The Vanishing Heirloom, People, Evidence, Suspects, Witnesses, Physical, "
        "Document, Other, James Carter, Emily Blackwood, Martha Quinn, Broken Cabinet Lock, Muddy Footprints, "
        "Spare Key Record, Old Note", "level-order visits the tree level by level");

    TestHelpers::check(tree.preorderAt(0, info) && info.id == "C001", "preorderAt 0 is the root");
    TestHelpers::check(tree.preorderAt(3, info) && info.id == "P001", "preorderAt 3 is the first suspect");
    TestHelpers::check(!tree.preorderAt(tree.count(), info), "preorderAt outside the tree fails");

    TestHelpers::check(tree.removeRecord("E009") && tree.count() == 13 && !tree.contains("C001-CAT-Other"),
        "removing the last record of a category also removes the empty category");
    TestHelpers::check(!tree.removeRecord("C001-PEOPLE"), "removeRecord does not delete a group that has children");
    TestHelpers::check(!tree.removeRecord("C001"), "removeRecord does not delete the root");
    TestHelpers::check(tree.removeRecord("P004") && tree.getInfo("C001-WITNESSES", info) && info.childCount == 0,
        "the Witnesses group stays even when it is empty");

    TestHelpers::check(tree.insert("C001-SUSPECTS", "P005", "Oscar Bell") && tree.contains("P005"),
        "insert adds a node under a parent");
    TestHelpers::check(!tree.insert("NOPE", "X1", "Lost"), "insert under a missing parent fails");
    TestHelpers::check(!tree.insert("C001-SUSPECTS", "P005", "Copy"), "insert of a duplicate ID fails");

    int before = tree.count();
    TestHelpers::check(tree.remove("C001-EVIDENCE") && tree.count() == before - 6 && !tree.contains("E001"),
        "remove deletes a whole subtree");

    std::ostringstream shown;
    tree.displayTree(shown);
    TestHelpers::check(shown.str().find("C001 The Vanishing Heirloom\n    People\n        Suspects\n") == 0,
        "displayTree indents each level");

    tree.setCase("C002", "The Last Broadcast");
    TestHelpers::check(tree.count() == 5 && !tree.contains("P001") && tree.contains("C002-PEOPLE"),
        "setCase for a new case clears the old tree");

    tree.clear();
    TestHelpers::check(tree.isEmpty() && tree.count() == 0 && tree.height() == -1, "clear frees every node");
}