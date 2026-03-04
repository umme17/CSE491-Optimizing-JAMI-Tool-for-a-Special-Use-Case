#include <iostream>
#include <vector>
#include <string>
#include <ctime>
#include <algorithm>
#include <cstdio>
using namespace std;

// Macros from ColPack (Definitions.h):contentReference[oaicite:5]{index=5}
#define STEP_DOWN(INPUT) ((INPUT) - 1)
#define STEP_UP(INPUT)   ((INPUT) + 1)
#define _UNKNOWN  (-1)
#define _FALSE    0
#define _TRUE     1

// Minimal GraphOrdering class with SL ordering method
class GraphOrdering {
public:
    vector<int> m_vi_Vertices;        // CSR index array (size = n+1)
    vector<int> m_vi_Edges;           // CSR adjacency list (size = 2*|E| for undirected graph)
    vector<int> m_vi_OrderedVertices; // Output ordering (size = n)
    string m_s_VertexOrderingVariant; // For internal check (not used by main)

    // Checks/sets ordering variant (as in ColPack):contentReference[oaicite:6]{index=6}
    int CheckVertexOrdering(string s) {
        if(m_s_VertexOrderingVariant.compare(s) == 0) {
            return _TRUE;
        }
        if(m_s_VertexOrderingVariant.compare("ALL") != 0) {
            m_s_VertexOrderingVariant = s;
        }
        return _FALSE;
    }

    // Wrapper that calls the serial implementation
    int SmallestLastOrdering() {
        return SmallestLastOrdering_serial();
    }

    // Exact SL ordering implementation from ColPack:contentReference[oaicite:7]{index=7}:contentReference[oaicite:8]{index=8}
    int SmallestLastOrdering_serial();
};

int GraphOrdering::SmallestLastOrdering_serial() {
    if (CheckVertexOrdering("SMALLEST_LAST_SERIAL") == _TRUE) {
        return _TRUE;
    }

    int i, u, l;
    int i_HighestInducedVertexDegree;
    int i_VertexCount, i_InducedVertexDegree;
    int i_VertexCountMinus1;
    int i_InducedVertexDegreeCount;
    int i_SelectedVertex, i_SelectedVertexCount;

    vector<int> vi_InducedVertexDegree;
    vector< vector<int> > vvi_GroupedInducedVertexDegree;
    vector<int> vi_VertexLocation;

    i_VertexCount = STEP_DOWN((signed)m_vi_Vertices.size());
    i_VertexCountMinus1 = i_VertexCount - 1;  // used for placing vertices in output

    vi_InducedVertexDegree.clear();
    vi_InducedVertexDegree.reserve(i_VertexCount);

    vvi_GroupedInducedVertexDegree.clear();
    vvi_GroupedInducedVertexDegree.resize(i_VertexCount);

    vi_VertexLocation.clear();
    vi_VertexLocation.reserve(i_VertexCount);

    i_SelectedVertex = _UNKNOWN;
    i_HighestInducedVertexDegree = _FALSE;

    // Compute degree of each vertex and group vertices by degree:contentReference[oaicite:9]{index=9}
    for (i = 0; i < i_VertexCount; i++) {
        // vertex degree = number of neighbors = CSR offset difference
        i_InducedVertexDegree = m_vi_Vertices[STEP_UP(i)] - m_vi_Vertices[i];
        vi_InducedVertexDegree.push_back(i_InducedVertexDegree);
        // append vertex i to bucket of its degree
        vvi_GroupedInducedVertexDegree[i_InducedVertexDegree].push_back(i);
        // record location of i in its bucket (for fast removal)
        vi_VertexLocation.push_back((int)vvi_GroupedInducedVertexDegree[i_InducedVertexDegree].size() - 1);
        if (i_HighestInducedVertexDegree < i_InducedVertexDegree) {
            i_HighestInducedVertexDegree = i_InducedVertexDegree;
        }
    }

    // Prepare output vector (size = n) and counters:contentReference[oaicite:10]{index=10}
    m_vi_OrderedVertices.clear();
    m_vi_OrderedVertices.resize(i_VertexCount, _UNKNOWN);

    i_SelectedVertexCount = _FALSE;
    int iMin = 1;

    // Repeatedly remove the smallest-degree vertex (breaking ties arbitrarily):contentReference[oaicite:11]{index=11}
    while (i_SelectedVertexCount < i_VertexCount) {
        // Ensure iMin is not pointing to an empty bucket below 1
        if (iMin > 0 && iMin < (int)vvi_GroupedInducedVertexDegree.size() && 
            vvi_GroupedInducedVertexDegree[iMin - 1].size() != _FALSE) {
            iMin--;
        }
        // Find the first non-empty bucket (smallest degree):contentReference[oaicite:12]{index=12}
        for (i = iMin; i < STEP_UP(i_HighestInducedVertexDegree) && i < (int)vvi_GroupedInducedVertexDegree.size(); i++) {
            i_InducedVertexDegreeCount = (int)vvi_GroupedInducedVertexDegree[i].size();
            if (i_InducedVertexDegreeCount != _FALSE) {
                i_SelectedVertex = vvi_GroupedInducedVertexDegree[i].back();
                // remove it from the bucket
                vvi_GroupedInducedVertexDegree[i].pop_back();
                break;
            } else {
                iMin++;
            }
        }
        // Decrement the degree of all neighbors of the removed vertex:contentReference[oaicite:13]{index=13}
        for (i = m_vi_Vertices[i_SelectedVertex]; i < m_vi_Vertices[STEP_UP(i_SelectedVertex)]; i++) {
            u = m_vi_Edges[i];
            if (u < 0 || u >= i_VertexCount || vi_InducedVertexDegree[u] == _UNKNOWN) {
                continue;
            }
            int curr_degree = vi_InducedVertexDegree[u];
            if (curr_degree < 0 || curr_degree >= (int)vvi_GroupedInducedVertexDegree.size()) {
                continue;
            }
            // Remove u from its current bucket by swapping with last element in the bucket
            if (vvi_GroupedInducedVertexDegree[curr_degree].size() > 1) {
                l = vvi_GroupedInducedVertexDegree[curr_degree].back();
                vvi_GroupedInducedVertexDegree[curr_degree][vi_VertexLocation[u]] = l;
                vi_VertexLocation[l] = vi_VertexLocation[u];
            }
            vvi_GroupedInducedVertexDegree[curr_degree].pop_back();
            // Decrease degree of u by 1 and re-insert into new bucket
            vi_InducedVertexDegree[u]--;
            if (vi_InducedVertexDegree[u] >= 0 && vi_InducedVertexDegree[u] < (int)vvi_GroupedInducedVertexDegree.size()) {
                vvi_GroupedInducedVertexDegree[vi_InducedVertexDegree[u]].push_back(u);
                vi_VertexLocation[u] = (int)vvi_GroupedInducedVertexDegree[vi_InducedVertexDegree[u]].size() - 1;
            }
        }
        // Mark the selected vertex as removed and place it in output:contentReference[oaicite:14]{index=14}
        vi_InducedVertexDegree[i_SelectedVertex] = _UNKNOWN;
        m_vi_OrderedVertices[i_VertexCountMinus1 - i_SelectedVertexCount] = i_SelectedVertex;
        i_SelectedVertexCount = STEP_UP(i_SelectedVertexCount);
    }

    // Clean up (clear temporary vectors):contentReference[oaicite:15]{index=15}
    vi_InducedVertexDegree.clear();
    vi_VertexLocation.clear();
    vvi_GroupedInducedVertexDegree.clear();

    return _TRUE;
}

int main(int argc, char* argv[]) {
    // Handle command line arguments
    if (argc > 1) {
        freopen(argv[1], "r", stdin);
    }

    int n;
    
    // Read all edges first to find actual max node
    vector<pair<int, int>> edges;
    int x, y;
    int max_node = 0;
    
    while (cin >> x >> y) {
        edges.push_back({x, y});
        max_node = max(max_node, max(x, y));
    }
    
    // Set n to accommodate all nodes
    n = max_node + 1;
    
    // Build adjacency list
    vector<vector<int>> adj(n);
    for (auto& edge : edges) {
        adj[edge.first].push_back(edge.second);
        adj[edge.second].push_back(edge.first);
    }
    
    // Start timing
    clock_t start_time = clock();
    
    // Build CSR representation in GraphOrdering fields
    GraphOrdering ordering;
    ordering.m_vi_Vertices.resize(n+1);
    ordering.m_vi_Vertices[0] = 0;
    for (int i = 0; i < n; i++) {
        ordering.m_vi_Vertices[i+1] = ordering.m_vi_Vertices[i] + (int)adj[i].size();
        for (int v : adj[i]) {
            ordering.m_vi_Edges.push_back(v);
        }
    }
    
    // Compute SL ordering
    ordering.SmallestLastOrdering();
    
    // Use the SL ordering to compute a graph coloring
    vector<int> colors(n, -1);
    int max_color = 0;
    
    // Color vertices in the order given by SL (which is reverse elimination order)
    for (int v : ordering.m_vi_OrderedVertices) {
        vector<bool> used_colors(n, false);
        
        // Check colors of neighbors
        for (int neighbor : adj[v]) {
            if (colors[neighbor] != -1) {
                used_colors[colors[neighbor]] = true;
            }
        }
        
        // Find first available color
        int color = 0;
        while (color < n && used_colors[color]) {
            color++;
        }
        
        colors[v] = color;
        max_color = max(max_color, color);
    }
    
    // Stop timing
    clock_t end_time = clock();
    int duration = (int)(((end_time - start_time) / double(CLOCKS_PER_SEC)) * 1000000); // Convert to microseconds
    
    // Output in the expected format
    int chromatic_number = max_color + 1;
    cout << "Chromatic Number: " << chromatic_number << endl;
    cout << "Time taken (coloring): " << duration << " microseconds" << endl;
    cout << "Time taken (full): " << duration << " microseconds" << endl;
    
    // Optional: show the coloring solution
    cout << endl;
    vector<vector<int>> color_classes(chromatic_number);
    for (int i = 0; i < n; i++) {
        color_classes[colors[i]].push_back(i);
    }
    
    for (int c = 0; c < chromatic_number; c++) {
        cout << "C-" << c << "\t= {";
        for (int i = 0; i < color_classes[c].size(); i++) {
            if (i > 0) cout << ", ";
            cout << color_classes[c][i];
        }
        cout << "}" << endl;
    }
    cout << "Total Number of Nodes = " << n << endl;
    
    return 0;
}
