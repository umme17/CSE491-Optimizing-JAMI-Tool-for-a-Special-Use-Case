#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <unordered_set>
#include <chrono>
#include <cstdlib>

using namespace std;

// ---------------------------------------------------------------------------
// Graph structure
// ---------------------------------------------------------------------------

struct Graph {
    int n = 0;
    int m = 0;
    int maxDeg = 0;
    vector<vector<int>> AList;
    vector<int> deg;
};

// ---------------------------------------------------------------------------
// Read edge list from stdin (0-indexed vertices)
// ---------------------------------------------------------------------------

Graph readInputFile() {
    Graph G;

    vector<pair<int,int>> edges;
    int x, y, max_node = -1;

    while (cin >> x >> y) {
        edges.push_back({x, y});
        max_node = max(max_node, max(x, y));
    }

    if (max_node < 0) return G;   // empty graph

    G.n = max_node + 1;
    G.deg.resize(G.n, 0);
    G.AList.resize(G.n, vector<int>());

    for (auto& e : edges) {
        G.AList[e.first].push_back(e.second);
        G.AList[e.second].push_back(e.first);
        G.deg[e.first]++;
        G.deg[e.second]++;
        G.m++;
    }

    G.maxDeg = *max_element(G.deg.begin(), G.deg.end());
    return G;
}

// ---------------------------------------------------------------------------
// Helper: relabel vertices of G according to permutation P
// P[old_label] = new_label
// ---------------------------------------------------------------------------

Graph relabelVertices(const Graph& G, const vector<int>& P) {
    Graph H;
    H.n = G.n;
    H.m = G.m;
    H.maxDeg = G.maxDeg;
    H.AList.resize(G.n, vector<int>());
    H.deg.resize(G.n, 0);

    for (int u = 0; u < G.n; u++) {
        for (int v : G.AList[u]) {
            H.AList[P[u]].push_back(P[v]);
            H.deg[P[u]]++;
        }
    }
    return H;
}

// ---------------------------------------------------------------------------
// Helper: when vertex u is assigned a color, remove it from the candidate
// set X and move all its uncolored neighbours from X into the excluded set Y.
// ---------------------------------------------------------------------------

void updateSets(const Graph& G, unordered_set<int>& X, unordered_set<int>& Y,
                const vector<int>& c, int u)
{
    X.erase(u);
    for (int v : G.AList[u]) {
        if (c[v] == -1) {
            X.erase(v);
            Y.insert(v);
        }
    }
}

// ---------------------------------------------------------------------------
// Greedy Independent Set coloring
//
// Repeatedly extracts maximal independent sets from the graph, assigning
// each set a distinct color. Vertices are processed in a random order
// (seeded from a non-deterministic source for true randomness).
//
// Returns c where c[v] is the color assigned to vertex v (0-based).
// ---------------------------------------------------------------------------

vector<int> greedyIS(const Graph& G) {
    // Build a truly random permutation using a non-deterministic seed
    vector<int> P(G.n);
    for (int v = 0; v < G.n; v++) P[v] = v;

    mt19937 rng(random_device{}());
    shuffle(P.begin(), P.end(), rng);

    // Work on a relabelled copy so the greedy order matches the permutation
    Graph H = relabelVertices(G, P);

    vector<int> c(H.n, -1);
    unordered_set<int> X, Y;
    for (int v = 0; v < H.n; v++) X.insert(v);

    int colorClass = 0;
    while (!X.empty()) {
        // Build maximal independent set as color class i:
        // pick any vertex from X, color it, exclude its neighbours.
        while (!X.empty()) {
            int u = *X.begin();
            c[u] = colorClass;
            updateSets(H, X, Y, c, u);
        }
        X.swap(Y);
        colorClass++;
    }

    // Map colors back to original vertex labels
    vector<int> result(G.n);
    for (int v = 0; v < G.n; v++) result[v] = c[P[v]];
    return result;
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int main(int argc, char* argv[]) {
    if (argc > 1) {
        if (!freopen(argv[1], "r", stdin)) {
            cerr << "Error: could not open file " << argv[1] << endl;
            return 1;
        }
    }

    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    Graph G = readInputFile();

    if (G.n == 0) {
        cerr << "Error: empty graph or no input." << endl;
        return 1;
    }

    auto start = chrono::high_resolution_clock::now();
    vector<int> c = greedyIS(G);
    auto end = chrono::high_resolution_clock::now();

    int duration = (int)chrono::duration_cast<chrono::microseconds>(end - start).count();
    int k = *max_element(c.begin(), c.end()) + 1;

    cout << "Chromatic Number: " << k << "\n";
    cout << "Time taken (coloring): " << duration << " microseconds\n";
    cout << "Time taken (full): "     << duration << " microseconds\n";

    return 0;
}