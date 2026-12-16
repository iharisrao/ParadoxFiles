#pragma once

#include <ostream>
#include <string>

struct TreeNodeInfo
{
    std::string id;
    std::string label;
    std::string parentId;
    std::string parentLabel;
    int childCount = 0;
    int level = 0;
    std::string path;
};

class CaseTree
{
public:
    CaseTree();
    ~CaseTree();

    CaseTree(const CaseTree&) = delete;
    CaseTree& operator=(const CaseTree&) = delete;

    void setCase(const std::string& caseId, const std::string& title);
    bool addPerson(const std::string& personId, const std::string& name, const std::string& type);
    bool addEvidence(const std::string& evidenceId, const std::string& title, const std::string& category);
    bool removeRecord(const std::string& id);

    bool insert(const std::string& parentId, const std::string& id, const std::string& label);
    bool remove(const std::string& id);
    bool contains(const std::string& id) const;
    bool getInfo(const std::string& id, TreeNodeInfo& info) const;

    int count() const;
    int height() const;
    bool isEmpty() const;
    void clear();

    bool preorderAt(int index, TreeNodeInfo& info) const;
    std::string preorder() const;
    std::string postorder() const;
    std::string levelOrder() const;
    void displayTree(std::ostream& out) const;

private:
    struct Node
    {
        std::string id;
        std::string label;
        Node* parent;
        Node* firstChild;
        Node* nextSibling;
    };

    static void addToList(std::string& list, const std::string& label);

    Node* findNode(Node* node, const std::string& id) const;
    Node* createNode(const std::string& id, const std::string& label);
    Node* findOrCreateGroup(Node* parent, const std::string& id, const std::string& label);
    void attachChild(Node* parent, Node* child);
    void detach(Node* node);
    void destroy(Node* node);
    int heightOf(Node* node) const;
    int levelOf(Node* node) const;
    int childCountOf(Node* node) const;
    std::string pathOf(Node* node) const;
    void fillInfo(Node* node, TreeNodeInfo& info) const;
    bool findAt(Node* node, int& remaining, TreeNodeInfo& info) const;
    void preorderWalk(Node* node, std::string& list) const;
    void postorderWalk(Node* node, std::string& list) const;
    void printWalk(Node* node, int depth, std::ostream& out) const;

    Node* root;
    int nodeCount;
    std::string caseId;
};