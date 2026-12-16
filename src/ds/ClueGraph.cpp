#include "ds/ClueGraph.h"
#include "ds/Queue.h"
#include "ds/Stack.h"

ClueGraph::ClueGraph(bool directedGraph)
    : firstVertex(nullptr), lastVertex(nullptr), directed(directedGraph)
{
}

ClueGraph::~ClueGraph()
{
    clear();
}

void ClueGraph::addToList(std::string& list, const std::string& label)
{
    if (!list.empty()) {
        list += ", ";
    }
    list += label;
}

bool ClueGraph::addVertex(const std::string& caseId, const std::string& id, const std::string& label, const std::string& type)
{
    if (caseId.empty() || id.empty() || findVertex(caseId, id) != nullptr) {
        return false;
    }

    Vertex* vertex = new Vertex;
    vertex->caseId = caseId;
    vertex->id = id;
    vertex->label = label;
    vertex->type = type;
    vertex->visited = false;
    vertex->parent = nullptr;
    vertex->firstEdge = nullptr;
    vertex->next = nullptr;

    if (lastVertex == nullptr) {
        firstVertex = vertex;
    }
    else {
        lastVertex->next = vertex;
    }
    lastVertex = vertex;
    return true;
}

bool ClueGraph::removeVertex(const std::string& caseId, const std::string& id)
{
    Vertex* target = findVertex(caseId, id);
    if (target == nullptr) {
        return false;
    }

    for (Vertex* other = firstVertex; other != nullptr; other = other->next) {
        if (other != target) {
            unlinkFrom(other, target);
        }
    }
    deleteEdges(target);
    unlinkVertex(target);
    delete target;
    return true;
}

bool ClueGraph::updateLabel(const std::string& caseId, const std::string& id, const std::string& label)
{
    Vertex* vertex = findVertex(caseId, id);
    if (vertex == nullptr) {
        return false;
    }
    vertex->label = label;
    return true;
}

bool ClueGraph::hasVertex(const std::string& caseId, const std::string& id) const
{
    return findVertex(caseId, id) != nullptr;
}

bool ClueGraph::addEdge(const std::string& caseId, const std::string& fromId, const std::string& toId)
{
    Vertex* from = findVertex(caseId, fromId);
    Vertex* to = findVertex(caseId, toId);
    if (from == nullptr || to == nullptr || from == to || isLinked(from, to)) {
        return false;
    }

    linkTo(from, to);
    if (!directed) {
        linkTo(to, from);
    }
    return true;
}

bool ClueGraph::removeEdge(const std::string& caseId, const std::string& fromId, const std::string& toId)
{
    Vertex* from = findVertex(caseId, fromId);
    Vertex* to = findVertex(caseId, toId);
    if (from == nullptr || to == nullptr || !unlinkFrom(from, to)) {
        return false;
    }

    if (!directed) {
        unlinkFrom(to, from);
    }
    return true;
}

bool ClueGraph::hasEdge(const std::string& caseId, const std::string& fromId, const std::string& toId) const
{
    Vertex* from = findVertex(caseId, fromId);
    Vertex* to = findVertex(caseId, toId);
    return from != nullptr && to != nullptr && isLinked(from, to);
}

int ClueGraph::degree(const std::string& caseId, const std::string& id) const
{
    Vertex* vertex = findVertex(caseId, id);
    if (vertex == nullptr) {
        return -1;
    }
    return edgesOf(vertex);
}

int ClueGraph::inDegree(const std::string& caseId, const std::string& id) const
{
    Vertex* target = findVertex(caseId, id);
    if (target == nullptr) {
        return -1;
    }

    int total = 0;
    for (Vertex* other = firstVertex; other != nullptr; other = other->next) {
        if (isLinked(other, target)) {
            total++;
        }
    }
    return total;
}

bool ClueGraph::neighbourAt(const std::string& caseId, const std::string& id, int index, std::string& neighbourId) const
{
    Vertex* vertex = findVertex(caseId, id);
    if (vertex == nullptr || index < 0) {
        return false;
    }

    int position = 0;
    for (Edge* edge = vertex->firstEdge; edge != nullptr; edge = edge->next) {
        if (position == index) {
            neighbourId = edge->to->id;
            return true;
        }
        position++;
    }
    return false;
}

int ClueGraph::vertexCount(const std::string& caseId) const
{
    int total = 0;
    for (Vertex* vertex = firstVertex; vertex != nullptr; vertex = vertex->next) {
        if (vertex->caseId == caseId) {
            total++;
        }
    }
    return total;
}

int ClueGraph::edgeCount(const std::string& caseId) const
{
    int total = 0;
    for (Vertex* vertex = firstVertex; vertex != nullptr; vertex = vertex->next) {
        if (vertex->caseId == caseId) {
            total += edgesOf(vertex);
        }
    }
    return directed ? total : total / 2;
}

bool ClueGraph::vertexAt(const std::string& caseId, int index, VertexInfo& info) const
{
    if (index < 0) {
        return false;
    }

    int position = 0;
    for (Vertex* vertex = firstVertex; vertex != nullptr; vertex = vertex->next) {
        if (vertex->caseId == caseId) {
            if (position == index) {
                fillInfo(vertex, info);
                return true;
            }
            position++;
        }
    }
    return false;
}

bool ClueGraph::mostConnected(const std::string& caseId, VertexInfo& info) const
{
    const Vertex* best = nullptr;
    int bestDegree = -1;

    for (Vertex* vertex = firstVertex; vertex != nullptr; vertex = vertex->next) {
        if (vertex->caseId == caseId) {
            int current = edgesOf(vertex);
            if (current > bestDegree) {
                best = vertex;
                bestDegree = current;
            }
        }
    }

    if (best == nullptr) {
        return false;
    }
    fillInfo(best, info);
    return true;
}

bool ClueGraph::isDirected() const
{
    return directed;
}

std::string ClueGraph::bfs(const std::string& caseId, const std::string& startId) const
{
    std::string order;
    Vertex* start = findVertex(caseId, startId);
    if (start == nullptr) {
        return order;
    }

    resetMarks(caseId);
    Queue<Vertex*> waiting;
    start->visited = true;
    waiting.enqueue(start);

    Vertex* current = nullptr;
    while (waiting.dequeue(current)) {
        addToList(order, current->label);
        for (Edge* edge = current->firstEdge; edge != nullptr; edge = edge->next) {
            if (!edge->to->visited) {
                edge->to->visited = true;
                waiting.enqueue(edge->to);
            }
        }
    }
    return order;
}

std::string ClueGraph::dfs(const std::string& caseId, const std::string& startId) const
{
    std::string order;
    Vertex* start = findVertex(caseId, startId);
    if (start == nullptr) {
        return order;
    }

    resetMarks(caseId);
    Stack<Vertex*> waiting;
    waiting.push(start);

    Vertex* current = nullptr;
    while (waiting.pop(current)) {
        if (current->visited) {
            continue;
        }
        current->visited = true;
        addToList(order, current->label);

        Stack<Vertex*> reversed;
        for (Edge* edge = current->firstEdge; edge != nullptr; edge = edge->next) {
            if (!edge->to->visited) {
                reversed.push(edge->to);
            }
        }

        Vertex* neighbour = nullptr;
        while (reversed.pop(neighbour)) {
            waiting.push(neighbour);
        }
    }
    return order;
}

bool ClueGraph::findPath(const std::string& caseId, const std::string& fromId, const std::string& toId, std::string& path) const
{
    path.clear();
    Vertex* start = findVertex(caseId, fromId);
    Vertex* goal = findVertex(caseId, toId);
    if (start == nullptr || goal == nullptr) {
        return false;
    }

    resetMarks(caseId);
    Queue<Vertex*> waiting;
    start->visited = true;
    waiting.enqueue(start);

    Vertex* current = nullptr;
    while (waiting.dequeue(current)) {
        if (current == goal) {
            break;
        }
        for (Edge* edge = current->firstEdge; edge != nullptr; edge = edge->next) {
            if (!edge->to->visited) {
                edge->to->visited = true;
                edge->to->parent = current;
                waiting.enqueue(edge->to);
            }
        }
    }

    if (!goal->visited) {
        return false;
    }

    for (Vertex* step = goal; step != nullptr; step = step->parent) {
        if (path.empty()) {
            path = step->label;
        }
        else {
            path = step->label + " -> " + path;
        }
    }
    return true;
}

void ClueGraph::removeCase(const std::string& caseId)
{
    Vertex* vertex = firstVertex;
    while (vertex != nullptr) {
        Vertex* next = vertex->next;
        if (vertex->caseId == caseId) {
            removeVertex(caseId, vertex->id);
        }
        vertex = next;
    }
}

void ClueGraph::clear()
{
    Vertex* vertex = firstVertex;
    while (vertex != nullptr) {
        Vertex* next = vertex->next;
        deleteEdges(vertex);
        delete vertex;
        vertex = next;
    }
    firstVertex = nullptr;
    lastVertex = nullptr;
}

void ClueGraph::display(const std::string& caseId, std::ostream& out) const
{
    bool any = false;
    for (Vertex* vertex = firstVertex; vertex != nullptr; vertex = vertex->next) {
        if (vertex->caseId != caseId) {
            continue;
        }
        any = true;
        out << vertex->label << " (" << edgesOf(vertex) << "):";
        for (Edge* edge = vertex->firstEdge; edge != nullptr; edge = edge->next) {
            out << " " << edge->to->label;
        }
        out << "\n";
    }
    if (!any) {
        out << "Board is empty.\n";
    }
}

ClueGraph::Vertex* ClueGraph::findVertex(const std::string& caseId, const std::string& id) const
{
    for (Vertex* vertex = firstVertex; vertex != nullptr; vertex = vertex->next) {
        if (vertex->caseId == caseId && vertex->id == id) {
            return vertex;
        }
    }
    return nullptr;
}

void ClueGraph::resetMarks(const std::string& caseId) const
{
    for (Vertex* vertex = firstVertex; vertex != nullptr; vertex = vertex->next) {
        if (vertex->caseId == caseId) {
            vertex->visited = false;
            vertex->parent = nullptr;
        }
    }
}

void ClueGraph::linkTo(Vertex* from, Vertex* to)
{
    Edge* edge = new Edge;
    edge->to = to;
    edge->next = nullptr;

    if (from->firstEdge == nullptr) {
        from->firstEdge = edge;
        return;
    }

    Edge* last = from->firstEdge;
    while (last->next != nullptr) {
        last = last->next;
    }
    last->next = edge;
}

bool ClueGraph::unlinkFrom(Vertex* from, Vertex* to)
{
    Edge* previous = nullptr;
    Edge* edge = from->firstEdge;
    while (edge != nullptr && edge->to != to) {
        previous = edge;
        edge = edge->next;
    }

    if (edge == nullptr) {
        return false;
    }

    if (previous == nullptr) {
        from->firstEdge = edge->next;
    }
    else {
        previous->next = edge->next;
    }
    delete edge;
    return true;
}

bool ClueGraph::isLinked(const Vertex* from, const Vertex* to) const
{
    for (Edge* edge = from->firstEdge; edge != nullptr; edge = edge->next) {
        if (edge->to == to) {
            return true;
        }
    }
    return false;
}

int ClueGraph::edgesOf(const Vertex* vertex) const
{
    int total = 0;
    for (Edge* edge = vertex->firstEdge; edge != nullptr; edge = edge->next) {
        total++;
    }
    return total;
}

void ClueGraph::deleteEdges(Vertex* vertex)
{
    Edge* edge = vertex->firstEdge;
    while (edge != nullptr) {
        Edge* next = edge->next;
        delete edge;
        edge = next;
    }
    vertex->firstEdge = nullptr;
}

void ClueGraph::unlinkVertex(Vertex* vertex)
{
    Vertex* previous = nullptr;
    Vertex* current = firstVertex;
    while (current != nullptr && current != vertex) {
        previous = current;
        current = current->next;
    }

    if (current == nullptr) {
        return;
    }

    if (previous == nullptr) {
        firstVertex = vertex->next;
    }
    else {
        previous->next = vertex->next;
    }

    if (lastVertex == vertex) {
        lastVertex = previous;
    }
}

void ClueGraph::fillInfo(const Vertex* vertex, VertexInfo& info) const
{
    info.caseId = vertex->caseId;
    info.id = vertex->id;
    info.label = vertex->label;
    info.type = vertex->type;
    info.degree = edgesOf(vertex);
}