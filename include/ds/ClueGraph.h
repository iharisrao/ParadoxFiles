#pragma once

#include <ostream>
#include <string>

struct VertexInfo
{
    std::string caseId;
    std::string id;
    std::string label;
    std::string type;
    int degree = 0;
};

class ClueGraph
{
public:
    explicit ClueGraph(bool directedGraph = false);
    ~ClueGraph();

    ClueGraph(const ClueGraph&) = delete;
    ClueGraph& operator=(const ClueGraph&) = delete;

    bool addVertex(const std::string& caseId, const std::string& id, const std::string& label, const std::string& type);
    bool removeVertex(const std::string& caseId, const std::string& id);
    bool updateLabel(const std::string& caseId, const std::string& id, const std::string& label);
    bool hasVertex(const std::string& caseId, const std::string& id) const;

    bool addEdge(const std::string& caseId, const std::string& fromId, const std::string& toId);
    bool removeEdge(const std::string& caseId, const std::string& fromId, const std::string& toId);
    bool hasEdge(const std::string& caseId, const std::string& fromId, const std::string& toId) const;

    int degree(const std::string& caseId, const std::string& id) const;
    int inDegree(const std::string& caseId, const std::string& id) const;
    bool neighbourAt(const std::string& caseId, const std::string& id, int index, std::string& neighbourId) const;
    int vertexCount(const std::string& caseId) const;
    int edgeCount(const std::string& caseId) const;
    bool vertexAt(const std::string& caseId, int index, VertexInfo& info) const;
    bool mostConnected(const std::string& caseId, VertexInfo& info) const;
    bool isDirected() const;

    std::string bfs(const std::string& caseId, const std::string& startId) const;
    std::string dfs(const std::string& caseId, const std::string& startId) const;
    bool findPath(const std::string& caseId, const std::string& fromId, const std::string& toId, std::string& path) const;

    void removeCase(const std::string& caseId);
    void clear();
    void display(const std::string& caseId, std::ostream& out) const;

private:
    struct Vertex;

    struct Edge
    {
        Vertex* to;
        Edge* next;
    };

    struct Vertex
    {
        std::string caseId;
        std::string id;
        std::string label;
        std::string type;
        bool visited;
        Vertex* parent;
        Edge* firstEdge;
        Vertex* next;
    };

    static void addToList(std::string& list, const std::string& label);

    Vertex* findVertex(const std::string& caseId, const std::string& id) const;
    void resetMarks(const std::string& caseId) const;
    void linkTo(Vertex* from, Vertex* to);
    bool unlinkFrom(Vertex* from, Vertex* to);
    bool isLinked(const Vertex* from, const Vertex* to) const;
    int edgesOf(const Vertex* vertex) const;
    void deleteEdges(Vertex* vertex);
    void unlinkVertex(Vertex* vertex);
    void fillInfo(const Vertex* vertex, VertexInfo& info) const;

    Vertex* firstVertex;
    Vertex* lastVertex;
    bool directed;
};