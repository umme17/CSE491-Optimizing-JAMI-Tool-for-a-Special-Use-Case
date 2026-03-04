// A C++ program to implement the DSatur algorithm for graph
// coloring

#include <iostream>
#include <set>
#include <tuple>
#include <vector>
using namespace std;

// Struct to store information
// on each uncoloured vertex
#define fast_io ios_base::sync_with_stdio(false), cin.tie(NULL);

struct nodeInfo {
    int sat; // Saturation degree of the vertex
    int deg; // Degree in the uncoloured subgraph
    int vertex; // Index of vertex
};
struct maxSat {
    bool operator()(const nodeInfo& lhs,
                    const nodeInfo& rhs) const
    {
        // Compares two nodes by
        // saturation degree, then
        // degree in the subgraph,
        // then vertex label
        return tie(lhs.sat, lhs.deg, lhs.vertex)
               > tie(rhs.sat, rhs.deg, rhs.vertex);
    }
};

// Class representing
// an undirected graph
class Graph {
public:
    int n;
    vector<vector<int> > adj;

    // Constructor and destructor
    Graph(int numNodes)
    {
        n = numNodes;
        adj.resize(n + 1, vector<int>());
    }
    ~Graph() { adj.clear(); }

    // Function to add an edge to graph
    void addEdge(int u, int v);

    // Colour the graph
    // using the DSatur algorithm
    void DSatur();
};

void Graph::addEdge(int u, int v)
{
    adj[u].push_back(v);
    adj[v].push_back(u);
}

// Assigns colors (starting from 0)
// to all vertices and
// prints the assignment of colors
void Graph::DSatur()
{
    int u, i;
    vector<bool> used(n, false);
    vector<int> c(n), d(n);
    vector<set<int> > adjCols(n);
    set<nodeInfo, maxSat> Q;
    set<nodeInfo, maxSat>::iterator maxPtr;
    set < int > color;

    // Initialise the data structures.
    // These are a (binary
    // tree) priority queue, a set
    // of colours adjacent to
    // each uncoloured vertex
    // (initially empty) and the
    // degree d(v) of each uncoloured
    // vertex in the graph
    // induced by uncoloured vertices
    for (u = 0; u < n; u++) {
        c[u] = -1;
        d[u] = adj[u].size();
        adjCols[u] = set<int>();
        Q.emplace(nodeInfo{ 0, d[u], u });
    }

    while (!Q.empty()) {

        // Choose the vertex u
        // with highest saturation
        // degree, breaking ties with d.
        // Remove u from the priority queue
        maxPtr = Q.begin();
        u = (*maxPtr).vertex;
        Q.erase(maxPtr);

        // Identify the lowest feasible
        // colour i for vertex u
        for (int v : adj[u])
            if (c[v] != -1)
                used[c[v]] = true;
        for (i = 0; i < used.size(); i++)
            if (used[i] == false)
                break;
        for (int v : adj[u])
            if (c[v] != -1)
                used[c[v]] = false;

        // Assign vertex u to colour i
        c[u] = i;
        color.insert(i);

        // Update the saturation degrees and
        // degrees of all uncoloured neighbours;
        // hence modify their corresponding
        // elements in the priority queue
        for (int v : adj[u]) {
            if (c[v] == -1) {
                Q.erase(
                    { int(adjCols[v].size()), d[v], v });
                adjCols[v].insert(i);
                d[v]--;
                Q.emplace(nodeInfo{ int(adjCols[v].size()),
                                    d[v], v });
            }
        }
    }

    cout << "number of color used is " << color.size();
}

// Driver Code
int main(int argc, char* argv[])
{
    if (argc < 2) {
        cerr << "Usage: ./color_algo <input_file>" << endl;
        return 1;
    }

    freopen(argv[1], "r", stdin);  // Input from command-line argument
    fast_io;

    int n, x, y;
    vector<pair<int, int>> edges;
    int max_node = 0;

    while (cin >> x >> y) {
        edges.push_back({x, y});
        max_node = max(max_node, max(x, y));
    }

    n = max_node + 1;
    Graph G(n + 1);

    for (auto& e : edges)
        G.addEdge(e.first + 1, e.second + 1);

    using namespace std::chrono;
    auto start = high_resolution_clock::now();

    // We'll need to get the chromatic number from DSatur, so modify DSatur to return it
    int chromatic = 0;
    auto color_start = high_resolution_clock::now();
    // We'll use a lambda to capture chromatic number
    auto DSatur_with_chromatic = [&]() {
        int u, i;
        vector<bool> used(n + 1, false);
        vector<int> c(n + 1), d(n + 1);
        vector<set<int> > adjCols(n + 1);
        set<nodeInfo, maxSat> Q;
        set<nodeInfo, maxSat>::iterator maxPtr;
        set < int > color;

        for (u = 0; u < n + 1; u++) {
            c[u] = -1;
            d[u] = G.adj[u].size();
            adjCols[u] = set<int>();
            Q.emplace(nodeInfo{ 0, d[u], u });
        }

        while (!Q.empty()) {
            maxPtr = Q.begin();
            u = (*maxPtr).vertex;
            Q.erase(maxPtr);
            for (int v : G.adj[u])
                if (c[v] != -1)
                    used[c[v]] = true;
            for (i = 0; i < used.size(); i++)
                if (used[i] == false)
                    break;
            for (int v : G.adj[u])
                if (c[v] != -1)
                    used[c[v]] = false;
            c[u] = i;
            color.insert(i);
            for (int v : G.adj[u]) {
                if (c[v] == -1) {
                    Q.erase(
                        { int(adjCols[v].size()), d[v], v });
                    adjCols[v].insert(i);
                    d[v]--;
                    Q.emplace(nodeInfo{ int(adjCols[v].size()),
                                        d[v], v });
                }
            }
        }
        chromatic = color.size();
    };

    DSatur_with_chromatic();
    auto color_end = high_resolution_clock::now();

    cout << "Chromatic Number: " << chromatic << endl;
    auto color_duration = duration_cast<microseconds>(color_end - color_start);
    auto total_duration = duration_cast<microseconds>(color_end - start);
    cout << "Time taken (coloring): " << color_duration.count() << " microseconds" << endl;
    cout << "Time taken (full): " << total_duration.count() << " microseconds" << endl;
    cout << endl << endl;

    return 0;
}






