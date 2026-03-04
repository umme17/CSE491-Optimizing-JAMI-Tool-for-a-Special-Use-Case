#include <iostream>
#include <vector>
#include <algorithm>
#include <cstring>
#include <chrono>

using namespace std;
using namespace std::chrono;

class Graph {
    int n; // Number of vertices
    vector<vector<int>> adj; // Adjacency list

public:
    Graph(int numNodes) {
        n = numNodes;
        adj.resize(n + 1); // 1-based indexing for simplicity
    }

    // Add an edge (undirected)
    void addEdge(int u, int v) {
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    // Perform greedy coloring using Largest Degree First ordering
    vector<int> greedyColoring() {
        vector<int> deg(n + 1, 0);        // Degree of each vertex
        vector<int> col(n + 1, 0);        // Color assigned to each vertex
        vector<bool> takenCols(n + 1, false); // takenCols[c] = true if color c is used by a neighbor

        // Step 2: Compute degree of each vertex
        for (int v = 1; v <= n; v++) {
            deg[v] = adj[v].size();
        }

        // Step 5: Sort vertices in descending order of degree
        vector<int> vert(n);
        for (int i = 0; i < n; i++) {
            vert[i] = i + 1; // Vertices 1 to n
        }
        sort(vert.begin(), vert.end(), [&](int a, int b) {
            return deg[a] > deg[b]; // Higher degree first
        });

        // Step 6: Process each vertex in sorted order
        for (int i = 0; i < n; i++) {
            int v = vert[i]; // Step 7: Select vertex v

            // Step 8-13: Mark colors used by adjacent vertices
            for (int u : adj[v]) {
                if (col[u] != 0) {
                    takenCols[col[u]] = true;
                }
            }

            // Step 14-18: Find the smallest available color
            int c = 1;
            while (takenCols[c]) {
                c++;
            }
            col[v] = c; // Step 19: Assign color

            // Step 20-25: Reset takenCols for next iteration
            for (int u : adj[v]) {
                if (col[u] != 0) {
                    takenCols[col[u]] = false;
                }
            }
        }

        return col; // Step 27: Return coloring
    }

    // Print the result
    void printColoring(const vector<int>& col) {
        int maxColor = 0;
        for (int v = 1; v <= n; v++) {
            cout << "Vertex " << v << " ---> Color " << col[v] << endl;
            if (col[v] > maxColor) maxColor = col[v];
        }
        cout << "Number of colors used: " << maxColor << endl;
    }
};

// Driver code
int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: ./color_algo <input_file>" << endl;
        return 1;
    }

    freopen(argv[1], "r", stdin);  // Input from command-line argument
    ios_base::sync_with_stdio(false); cin.tie(NULL);

    int n, x, y;
    vector<pair<int, int>> edges;
    int max_node = 0;

    while (cin >> x >> y) {
        edges.push_back({x, y});
        max_node = max(max_node, max(x, y));
    }

    n = max_node + 1;
    Graph G(n);

    for (auto& e : edges) {
        G.addEdge(e.first + 1, e.second + 1);
    }

    auto start = high_resolution_clock::now();
    auto color_start = high_resolution_clock::now();
    vector<int> coloring = G.greedyColoring();
    auto color_end = high_resolution_clock::now();
    auto end = color_end;

    int maxColor = 0;
    for (int v = 1; v <= n; v++) {
        if (coloring[v] > maxColor) maxColor = coloring[v];
    }
    cout << "Chromatic Number: " << maxColor << endl;
    auto color_duration = duration_cast<microseconds>(color_end - color_start);
    auto total_duration = duration_cast<microseconds>(end - start);
    cout << "Time taken (coloring): " << color_duration.count() << " microseconds" << endl;
    cout << "Time taken (full): " << total_duration.count() << " microseconds" << endl;
    cout << endl << endl;

    return 0;
}




