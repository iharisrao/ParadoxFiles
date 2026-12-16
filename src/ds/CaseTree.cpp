#include "ds/CaseTree.h"
#include "ds/Queue.h"

CaseTree::CaseTree()
    : root(nullptr), nodeCount(0)
{
}

CaseTree::~CaseTree()
{
    clear();
}

void CaseTree::addToList(std::string& list, const std::string& label)
{
    if (!list.empty()) {
        list += ", ";
    }
    list += label;
}

CaseTree::Node* CaseTree::createNode(const std::string& id, const std::string& label)
{
    Node* node = new Node;
    node->id = id;
    node->label = label;
    node->parent = nullptr;
    node->firstChild = nullptr;
    node->nextSibling = nullptr;
    nodeCount++;
    return node;
}

void CaseTree::setCase(const std::string& id, const std::string& title)
{
    clear();
    caseId = id;

    root = createNode(caseId, caseId + " " + title);

    Node* people = createNode(caseId + "-PEOPLE", "People");
    attachChild(root, people);
    attachChild(people, createNode(caseId + "-SUSPECTS", "Suspects"));
    attachChild(people, createNode(caseId + "-WITNESSES", "Witnesses"));

    attachChild(root, createNode(caseId + "-EVIDENCE", "Evidence"));
}

bool CaseTree::addPerson(const std::string& personId, const std::string& name, const std::string& type)
{
    if (root == nullptr || personId.empty() || contains(personId)) {
        return false;
    }

    if (type == "Suspect") {
        return insert(caseId + "-SUSPECTS", personId, name);
    }
    if (type == "Witness") {
        return insert(caseId + "-WITNESSES", personId, name);
    }
    return false;
}

bool CaseTree::addEvidence(const std::string& evidenceId, const std::string& title, const std::string& category)
{
    if (root == nullptr || evidenceId.empty() || contains(evidenceId)) {
        return false;
    }

    Node* evidenceGroup = findNode(root, caseId + "-EVIDENCE");
    if (evidenceGroup == nullptr) {
        return false;
    }

    std::string groupName = category.empty() ? "Other" : category;
    Node* categoryNode = findOrCreateGroup(evidenceGroup, caseId + "-CAT-" + groupName, groupName);
    attachChild(categoryNode, createNode(evidenceId, title));
    return true;
}

bool CaseTree::removeRecord(const std::string& id)
{
    Node* node = findNode(root, id);
    if (node == nullptr || node == root || node->firstChild != nullptr) {
        return false;
    }

    Node* parent = node->parent;
    detach(node);
    destroy(node);

    bool emptyCategory = parent->firstChild == nullptr
        && parent->parent != nullptr
        && parent->parent->id == caseId + "-EVIDENCE";
    if (emptyCategory) {
        detach(parent);
        destroy(parent);
    }
    return true;
}

bool CaseTree::insert(const std::string& parentId, const std::string& id, const std::string& label)
{
    if (id.empty() || contains(id)) {
        return false;
    }

    if (root == nullptr) {
        if (!parentId.empty()) {
            return false;
        }
        root = createNode(id, label);
        return true;
    }

    Node* parent = findNode(root, parentId);
    if (parent == nullptr) {
        return false;
    }

    attachChild(parent, createNode(id, label));
    return true;
}

bool CaseTree::remove(const std::string& id)
{
    Node* node = findNode(root, id);
    if (node == nullptr) {
        return false;
    }

    if (node == root) {
        clear();
        return true;
    }

    detach(node);
    destroy(node);
    return true;
}

bool CaseTree::contains(const std::string& id) const
{
    return findNode(root, id) != nullptr;
}

bool CaseTree::getInfo(const std::string& id, TreeNodeInfo& info) const
{
    Node* node = findNode(root, id);
    if (node == nullptr) {
        return false;
    }
    fillInfo(node, info);
    return true;
}

int CaseTree::count() const
{
    return nodeCount;
}

int CaseTree::height() const
{
    return heightOf(root);
}

bool CaseTree::isEmpty() const
{
    return root == nullptr;
}

void CaseTree::clear()
{
    destroy(root);
    root = nullptr;
    nodeCount = 0;
    caseId.clear();
}

bool CaseTree::preorderAt(int index, TreeNodeInfo& info) const
{
    if (index < 0 || index >= nodeCount) {
        return false;
    }
    int remaining = index;
    return findAt(root, remaining, info);
}

std::string CaseTree::preorder() const
{
    std::string list;
    preorderWalk(root, list);
    return list;
}

std::string CaseTree::postorder() const
{
    std::string list;
    postorderWalk(root, list);
    return list;
}

std::string CaseTree::levelOrder() const
{
    std::string list;
    if (root == nullptr) {
        return list;
    }

    Queue<Node*> waiting;
    waiting.enqueue(root);

    Node* node = nullptr;
    while (waiting.dequeue(node)) {
        addToList(list, node->label);
        for (Node* child = node->firstChild; child != nullptr; child = child->nextSibling) {
            waiting.enqueue(child);
        }
    }
    return list;
}

void CaseTree::displayTree(std::ostream& out) const
{
    if (root == nullptr) {
        out << "Tree is empty.\n";
        return;
    }
    printWalk(root, 0, out);
}

CaseTree::Node* CaseTree::findNode(Node* node, const std::string& id) const
{
    if (node == nullptr) {
        return nullptr;
    }
    if (node->id == id) {
        return node;
    }

    for (Node* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        Node* found = findNode(child, id);
        if (found != nullptr) {
            return found;
        }
    }
    return nullptr;
}

CaseTree::Node* CaseTree::findOrCreateGroup(Node* parent, const std::string& id, const std::string& label)
{
    for (Node* child = parent->firstChild; child != nullptr; child = child->nextSibling) {
        if (child->id == id) {
            return child;
        }
    }

    Node* group = createNode(id, label);
    attachChild(parent, group);
    return group;
}

void CaseTree::attachChild(Node* parent, Node* child)
{
    child->parent = parent;
    child->nextSibling = nullptr;

    if (parent->firstChild == nullptr) {
        parent->firstChild = child;
        return;
    }

    Node* last = parent->firstChild;
    while (last->nextSibling != nullptr) {
        last = last->nextSibling;
    }
    last->nextSibling = child;
}

void CaseTree::detach(Node* node)
{
    Node* parent = node->parent;
    if (parent == nullptr) {
        return;
    }

    if (parent->firstChild == node) {
        parent->firstChild = node->nextSibling;
    }
    else {
        Node* previous = parent->firstChild;
        while (previous->nextSibling != node) {
            previous = previous->nextSibling;
        }
        previous->nextSibling = node->nextSibling;
    }

    node->parent = nullptr;
    node->nextSibling = nullptr;
}

void CaseTree::destroy(Node* node)
{
    if (node == nullptr) {
        return;
    }

    Node* child = node->firstChild;
    while (child != nullptr) {
        Node* next = child->nextSibling;
        destroy(child);
        child = next;
    }

    delete node;
    nodeCount--;
}

int CaseTree::heightOf(Node* node) const
{
    if (node == nullptr) {
        return -1;
    }

    int tallest = -1;
    for (Node* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        int childHeight = heightOf(child);
        if (childHeight > tallest) {
            tallest = childHeight;
        }
    }
    return tallest + 1;
}

int CaseTree::levelOf(Node* node) const
{
    int level = 0;
    while (node->parent != nullptr) {
        level++;
        node = node->parent;
    }
    return level;
}

int CaseTree::childCountOf(Node* node) const
{
    int total = 0;
    for (Node* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        total++;
    }
    return total;
}

std::string CaseTree::pathOf(Node* node) const
{
    std::string path = node->label;
    for (Node* above = node->parent; above != nullptr; above = above->parent) {
        path = above->label + " > " + path;
    }
    return path;
}

void CaseTree::fillInfo(Node* node, TreeNodeInfo& info) const
{
    info.id = node->id;
    info.label = node->label;
    info.parentId = node->parent != nullptr ? node->parent->id : "";
    info.parentLabel = node->parent != nullptr ? node->parent->label : "";
    info.childCount = childCountOf(node);
    info.level = levelOf(node);
    info.path = pathOf(node);
}

bool CaseTree::findAt(Node* node, int& remaining, TreeNodeInfo& info) const
{
    if (node == nullptr) {
        return false;
    }
    if (remaining == 0) {
        fillInfo(node, info);
        return true;
    }

    remaining--;
    for (Node* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        if (findAt(child, remaining, info)) {
            return true;
        }
    }
    return false;
}

void CaseTree::preorderWalk(Node* node, std::string& list) const
{
    if (node == nullptr) {
        return;
    }
    addToList(list, node->label);
    for (Node* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        preorderWalk(child, list);
    }
}

void CaseTree::postorderWalk(Node* node, std::string& list) const
{
    if (node == nullptr) {
        return;
    }
    for (Node* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        postorderWalk(child, list);
    }
    addToList(list, node->label);
}

void CaseTree::printWalk(Node* node, int depth, std::ostream& out) const
{
    out << std::string(static_cast<std::size_t>(depth) * 4, ' ') << node->label << "\n";
    for (Node* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        printWalk(child, depth + 1, out);
    }
}