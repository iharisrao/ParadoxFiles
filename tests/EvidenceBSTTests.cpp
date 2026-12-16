#include <string>
#include "TestHelpers.h"
#include "Tests.h"
#include "ds/EvidenceBST.h"

void runEvidenceBSTTests()
{
    TestHelpers::section("EvidenceBST (Binary Search Tree)");

    EvidenceBST bst;
    std::string evidenceId;
    std::string title;

    TestHelpers::check(bst.isEmpty() && bst.count() == 0 && bst.height() == -1, "new tree is empty with height -1");
    TestHelpers::check(!bst.searchByTitle("Glove", evidenceId) && !bst.remove("Glove", "E001"),
        "search and delete on an empty tree fail");
    TestHelpers::check(bst.inorder().empty(), "traversal of an empty tree is empty");

    bst.insert("Broken Cabinet Lock", "E001");
    TestHelpers::check(bst.count() == 1 && bst.height() == 0, "one node has height 0");

    bst.insert("Muddy Footprints", "E002");
    bst.insert("Spare Key Record", "E003");
    bst.insert("Security Log", "E004");
    bst.insert("Torn Receipt", "E005");
    TestHelpers::check(bst.count() == 5 && bst.height() == 3, "five titles in this order give height 3 (not balanced)");

    TestHelpers::check(bst.inorder() == "Broken Cabinet Lock, Muddy Footprints, Security Log, Spare Key Record, Torn Receipt",
        "in-order traversal gives A-Z order");
    TestHelpers::check(bst.preorder() == "Broken Cabinet Lock, Muddy Footprints, Spare Key Record, Security Log, Torn Receipt",
        "pre-order traversal visits the root first");
    TestHelpers::check(bst.postorder() == "Security Log, Torn Receipt, Spare Key Record, Muddy Footprints, Broken Cabinet Lock",
        "post-order traversal visits the root last");

    TestHelpers::check(bst.searchByTitle("spare key record", evidenceId) && evidenceId == "E003",
        "search ignores upper and lower case");
    TestHelpers::check(!bst.searchByTitle("Glove", evidenceId), "search for a missing title fails");

    TestHelpers::check(!bst.insert("Torn Receipt", "E005"), "the same title and ID cannot be added twice");
    TestHelpers::check(bst.insert("Torn Receipt", "E006") && bst.count() == 6 && bst.contains("Torn Receipt", "E006"),
        "the same title with another ID is allowed");

    TestHelpers::check(bst.inorderAt(0, title, evidenceId) && title == "Broken Cabinet Lock",
        "inorderAt 0 gives the first title A-Z");
    TestHelpers::check(bst.inorderAt(5, title, evidenceId) && evidenceId == "E006",
        "inorderAt 5 gives the last title A-Z");
    TestHelpers::check(!bst.inorderAt(6, title, evidenceId) && !bst.inorderAt(-1, title, evidenceId),
        "inorderAt outside the range fails");

    TestHelpers::check(bst.remove("Torn Receipt", "E006") && !bst.contains("Torn Receipt", "E006") && bst.count() == 5,
        "delete a leaf node");
    TestHelpers::check(bst.remove("Muddy Footprints", "E002")
        && bst.preorder() == "Broken Cabinet Lock, Spare Key Record, Security Log, Torn Receipt",
        "delete a node with one child: the child moves up");
    TestHelpers::check(bst.remove("Spare Key Record", "E003")
        && bst.preorder() == "Broken Cabinet Lock, Torn Receipt, Security Log",
        "delete a node with two children: the in-order successor takes its place");
    TestHelpers::check(bst.inorder() == "Broken Cabinet Lock, Security Log, Torn Receipt",
        "in-order is still sorted after the deletes");

    TestHelpers::check(bst.remove("Broken Cabinet Lock", "E001") && bst.preorder() == "Torn Receipt, Security Log"
        && bst.count() == 2 && bst.height() == 1, "delete the root node");
    TestHelpers::check(!bst.remove("Glove", "E009"), "delete of a missing title fails");
    TestHelpers::check(!bst.remove("Torn Receipt", "E999"), "delete needs the right ID too");

    bst.clear();
    TestHelpers::check(bst.isEmpty() && bst.count() == 0 && bst.height() == -1, "clear frees every node");
}