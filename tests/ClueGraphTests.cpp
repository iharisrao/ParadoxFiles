#include <sstream>
#include <string>
#include "TestHelpers.h"
#include "Tests.h"
#include "ds/ClueGraph.h"

void runClueGraphTests()
{
    TestHelpers::section("ClueGraph (Graph)");

    ClueGraph graph;
    VertexInfo info;
    std::string path;

    TestHelpers::check(!graph.isDirected() && graph.vertexCount("C001") == 0 && graph.edgeCount("C001") == 0,
        "new undirected graph is empty");
    TestHelpers::check(graph.bfs("C001", "P001").empty() && !graph.mostConnected("C001", info),
        "BFS and most connected on an empty graph give nothing");

    graph.addVertex("C001", "P001", "James Carter", "Person");
    graph.addVertex("C001", "P002", "Emily Blackwood", "Person");
    graph.addVertex("C001", "P003", "Robert Hayes", "Person");
    graph.addVertex("C001", "P004", "Martha Quinn", "Person");
    graph.addVertex("C001", "P005", "Oscar Bell", "Person");
    graph.addVertex("C001", "E001", "Broken Cabinet Lock", "Evidence");
    graph.addVertex("C001", "E002", "Muddy Footprints", "Evidence");
    graph.addVertex("C001", "E003", "Spare Key Record", "Evidence");
    graph.addVertex("C001", "E004", "Security Log", "Evidence");
    graph.addVertex("C001", "E005", "Torn Receipt", "Evidence");
    TestHelpers::check(!graph.addVertex("C001", "P001", "Copy", "Person"), "a duplicate vertex is rejected");
    TestHelpers::check(!graph.addVertex("C001", "", "Empty", "Person"), "a vertex needs an ID");
    TestHelpers::check(graph.addVertex("C002", "P001", "Victor Lane", "Person"), "the same ID in another case is allowed");
    TestHelpers::check(graph.vertexCount("C001") == 10 && graph.vertexCount("C002") == 1, "vertices are counted per case");

    graph.addEdge("C001", "P001", "E001");
    graph.addEdge("C001", "P001", "E003");
    graph.addEdge("C001", "P001", "E002");
    graph.addEdge("C001", "P002", "E005");
    graph.addEdge("C001", "P002", "E002");
    graph.addEdge("C001", "P003", "E004");
    graph.addEdge("C001", "P004", "P005");
    graph.addEdge("C001", "P004", "E004");
    TestHelpers::check(!graph.addEdge("C001", "P001", "P001"), "a self-loop is rejected");
    TestHelpers::check(!graph.addEdge("C001", "E001", "P001"), "a duplicate edge is rejected in either direction");
    TestHelpers::check(!graph.addEdge("C001", "P001", "E999"), "an edge to a missing vertex is rejected");
    TestHelpers::check(!graph.addEdge("C002", "P001", "E001"), "an edge cannot cross into another case");
    TestHelpers::check(graph.edgeCount("C001") == 8, "edgeCount counts each undirected edge once");
    TestHelpers::check(graph.hasEdge("C001", "P001", "E001") && graph.hasEdge("C001", "E001", "P001"),
        "an undirected edge works in both directions");

    TestHelpers::check(graph.degree("C001", "P001") == 3 && graph.degree("C001", "E002") == 2
        && graph.degree("C001", "P005") == 1, "degree counts the edges of a vertex");
    TestHelpers::check(graph.degree("C001", "X1") == -1, "degree of a missing vertex is -1");
    int degreeSum = 0;
    for (int i = 0; i < graph.vertexCount("C001"); i++) {
        if (graph.vertexAt("C001", i, info)) {
            degreeSum += info.degree;
        }
    }
    TestHelpers::check(degreeSum == 2 * graph.edgeCount("C001"), "the sum of all degrees is twice the number of edges");
    TestHelpers::check(graph.mostConnected("C001", info) && info.id == "P001" && info.degree == 3,
        "mostConnected finds the vertex with the highest degree");

    TestHelpers::check(graph.bfs("C001", "P001")
        == "James Carter, Broken Cabinet Lock, Spare Key Record, Muddy Footprints, Emily Blackwood, Torn Receipt",
        "BFS from James visits only the items connected to him");
    TestHelpers::check(graph.findPath("C001", "P005", "P003", path)
        && path == "Oscar Bell -> Martha Quinn -> Security Log -> Robert Hayes", "findPath gives the shortest chain");
    TestHelpers::check(!graph.findPath("C001", "P005", "E005", path) && path.empty(),
        "findPath says when two items are not connected");

    std::string neighbour;
    TestHelpers::check(graph.neighbourAt("C001", "P001", 0, neighbour) && neighbour == "E001",
        "neighbourAt reads the adjacency list");
    TestHelpers::check(!graph.neighbourAt("C001", "P001", 3, neighbour), "neighbourAt outside the list fails");

    TestHelpers::check(graph.removeEdge("C001", "P005", "P004") && !graph.hasEdge("C001", "P004", "P005"),
        "removeEdge removes the edge in both directions");
    TestHelpers::check(!graph.removeEdge("C001", "P005", "P004"), "removing a missing edge fails");

    TestHelpers::check(graph.updateLabel("C001", "E004", "Camera Log")
        && graph.bfs("C001", "P003") == "Robert Hayes, Camera Log, Martha Quinn", "updateLabel changes the vertex name");
    TestHelpers::check(graph.removeVertex("C001", "E004") && !graph.hasVertex("C001", "E004")
        && graph.degree("C001", "P003") == 0 && graph.edgeCount("C001") == 5,
        "removeVertex also deletes every edge to that vertex");
    TestHelpers::check(!graph.removeVertex("C001", "E004"), "removing a missing vertex fails");

    ClueGraph small;
    small.addVertex("T", "A", "A", "Person");
    small.addVertex("T", "B", "B", "Person");
    small.addVertex("T", "C", "C", "Person");
    small.addVertex("T", "D", "D", "Person");
    small.addVertex("T", "E", "E", "Person");
    small.addEdge("T", "A", "B");
    small.addEdge("T", "A", "C");
    small.addEdge("T", "B", "D");
    small.addEdge("T", "C", "E");
    TestHelpers::check(small.bfs("T", "A") == "A, B, C, D, E", "BFS (queue) visits level by level");
    TestHelpers::check(small.dfs("T", "A") == "A, B, D, C, E", "DFS (stack) goes deep before going wide");

    ClueGraph directed(true);
    directed.addVertex("T", "A", "A", "Person");
    directed.addVertex("T", "B", "B", "Person");
    directed.addVertex("T", "C", "C", "Person");
    directed.addEdge("T", "A", "B");
    directed.addEdge("T", "B", "C");
    directed.addEdge("T", "C", "A");
    TestHelpers::check(directed.isDirected() && directed.edgeCount("T") == 3, "directed graph counts every edge");
    TestHelpers::check(directed.hasEdge("T", "A", "B") && !directed.hasEdge("T", "B", "A"),
        "a directed edge works in one direction only");
    TestHelpers::check(directed.addEdge("T", "B", "A") && directed.edgeCount("T") == 4,
        "the opposite direction is a separate edge");
    TestHelpers::check(directed.degree("T", "B") == 2 && directed.inDegree("T", "B") == 1,
        "out-degree and in-degree are different in a directed graph");
    TestHelpers::check(directed.bfs("T", "B") == "B, C, A", "BFS follows the edge directions");
    TestHelpers::check(directed.removeEdge("T", "A", "B") && directed.hasEdge("T", "B", "A"),
        "removing A to B keeps B to A");

    graph.removeCase("C001");
    TestHelpers::check(graph.vertexCount("C001") == 0 && graph.vertexCount("C002") == 1,
        "removeCase deletes only the vertices of that case");
    std::ostringstream shown;
    graph.display("C002", shown);
    TestHelpers::check(shown.str() == "Victor Lane (0):\n", "display shows each vertex with its degree");

    graph.clear();
    TestHelpers::check(graph.vertexCount("C002") == 0, "clear frees every vertex and edge");
}