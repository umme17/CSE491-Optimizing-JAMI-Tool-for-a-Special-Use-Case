#include <iostream>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <climits>

using namespace std;
using namespace std::chrono;

#define fast_io ios_base::sync_with_stdio(false), cin.tie(NULL);

// ---------------------------------------------------------------------------
// Heap helpers  (max-heap keyed by incidence-degree, tie-break by degree then id)
// All vertices are 0-based throughout this file.
// ---------------------------------------------------------------------------

static inline bool compare(const uint32_t *w, const uint32_t *V, uint32_t i, uint32_t j)
{
    // Returns true if i should be above j in the max-heap
    if (w[i] != w[j])
        return w[i] > w[j];
    uint32_t di = V[i + 1] - V[i];
    uint32_t dj = V[j + 1] - V[j];
    if (di != dj)
        return di > dj;
    return i > j;
}

void heap_insert(uint32_t *heap, uint32_t *i_heap, const uint32_t *w,
                 const uint32_t *V, uint32_t *N, uint32_t x)
{
    *N += 1;
    uint32_t i = *N;
    i_heap[x] = i;
    heap[i] = x;

    uint32_t p = i >> 1;
    while (i != 1 && compare(w, V, x, heap[p]))
    {
        uint32_t y = heap[p];
        i_heap[y] = i;
        heap[i]   = y;
        i_heap[x] = p;
        heap[p]   = x;
        i         = p;
        p         = i >> 1;
    }
}

void heap_down(uint32_t *heap, uint32_t *i_heap, const uint32_t *w,
               const uint32_t *V, uint32_t N, uint32_t i)
{
    uint32_t left = i * 2, right = i * 2 + 1, largest = i;

    if (left  <= N && compare(w, V, heap[left],  heap[largest])) largest = left;
    if (right <= N && compare(w, V, heap[right], heap[largest])) largest = right;

    if (largest != i)
    {
        uint32_t x = heap[i];
        uint32_t y = heap[largest];
        i_heap[y] = i;
        i_heap[x] = largest;
        heap[i]       = y;
        heap[largest] = x;
        heap_down(heap, i_heap, w, V, N, largest);
    }
}

// Remove the element currently at heap position i (1-based).
void heap_remove(uint32_t *heap, uint32_t *i_heap, const uint32_t *w,
                 const uint32_t *V, uint32_t *N, uint32_t i)
{
    if (i == 0 || *N == 0) return;

    uint32_t x = heap[i];
    uint32_t y = heap[*N];

    heap[i]   = y;
    i_heap[y] = i;
    i_heap[x] = 0;          // mark x as not in heap
    heap[*N]  = UINT32_MAX;
    *N -= 1;

    if (i <= *N)
        heap_down(heap, i_heap, w, V, *N, i);
}

// ---------------------------------------------------------------------------
// Connected-components (iterative DFS to avoid stack-overflow on large graphs)
// ---------------------------------------------------------------------------

uint32_t find_cc(uint32_t N, const uint32_t *V, const uint32_t *E, uint32_t *cc)
{
    for (uint32_t i = 0; i < N; i++) cc[i] = UINT32_MAX;

    uint32_t t = 0;
    vector<uint32_t> stack;
    for (uint32_t u = 0; u < N; u++)
    {
        if (cc[u] != UINT32_MAX) continue;
        stack.push_back(u);
        while (!stack.empty())
        {
            uint32_t v = stack.back(); stack.pop_back();
            if (cc[v] != UINT32_MAX) continue;
            cc[v] = t;
            for (uint32_t i = V[v]; i < V[v + 1]; i++)
            {
                uint32_t w = E[i];
                if (cc[w] == UINT32_MAX)
                    stack.push_back(w);
            }
        }
        t++;
    }
    return t;
}

// ---------------------------------------------------------------------------
// Incidence-Degree ordering
//
// Produces p[v] = the position assigned to vertex v in the ordering
// (higher p  =>  colored earlier in the greedy pass).
// ---------------------------------------------------------------------------

void incidence_degree_ordering(uint32_t N, const uint32_t *V, const uint32_t *E,
                                double *p)
{
    uint32_t n_heap = 0;
    // heap is 1-based, size N+1
    uint32_t *heap   = (uint32_t*)malloc(sizeof(uint32_t) * (N + 1));
    // i_heap[v] = heap position of v; 0 means v is not in the heap
    uint32_t *i_heap = (uint32_t*)malloc(sizeof(uint32_t) * N);
    // incidence degree of each vertex (# ordered neighbours so far)
    uint32_t *id     = (uint32_t*)malloc(sizeof(uint32_t) * N);

    for (uint32_t i = 0; i <= N; i++) heap[i]   = UINT32_MAX;
    for (uint32_t i = 0; i < N;  i++) i_heap[i] = 0;
    for (uint32_t i = 0; i < N;  i++) id[i]     = 0;
    for (uint32_t i = 0; i < N;  i++) p[i]      = -1.0;

    // Connected components + max-degree seed per component
    uint32_t *cc = (uint32_t*)malloc(sizeof(uint32_t) * N);
    uint32_t n_cc = find_cc(N, V, E, cc);

    uint32_t *md = (uint32_t*)malloc(sizeof(uint32_t) * n_cc);
    for (uint32_t i = 0; i < n_cc; i++) md[i] = UINT32_MAX;

    for (uint32_t u = 0; u < N; u++)
    {
        uint32_t c = cc[u];
        if (md[c] == UINT32_MAX ||
            (V[u + 1] - V[u]) > (V[md[c] + 1] - V[md[c]]))
            md[c] = u;
    }

    // We assign positions from N down to 1.
    // Vertices pulled from the heap last get position 1 (lowest priority),
    // vertices pulled first get position N (highest priority).
    uint32_t t = N;

    // Seed with the max-degree vertex of component 0
    heap_insert(heap, i_heap, id, V, &n_heap, md[cc[0]]);

    // Track which components have been seeded
    vector<bool> seeded(n_cc, false);
    seeded[cc[0]] = true;

    for (uint32_t k = 0; k < N; k++)
    {
        // If heap is empty we have hit a new component — find its seed
        if (n_heap == 0)
        {
            // Find the first unordered vertex that belongs to an unseeded component
            for (uint32_t u = 0; u < N; u++)
            {
                if (p[u] < 0.0 && !seeded[cc[u]])
                {
                    seeded[cc[u]] = true;
                    heap_insert(heap, i_heap, id, V, &n_heap, md[cc[u]]);
                    break;
                }
            }
            if (n_heap == 0) break; // all vertices ordered
        }

        // Pull the highest-priority vertex
        uint32_t u = heap[1];
        heap_remove(heap, i_heap, id, V, &n_heap, 1);
        p[u] = (double)t;
        t--;

        // Update incidence degrees of unordered neighbours
        for (uint32_t i = V[u]; i < V[u + 1]; i++)
        {
            uint32_t v = E[i];
            if (p[v] >= 0.0) continue;   // already ordered

            uint32_t pos = i_heap[v];
            id[v]++;
            if (pos != 0)
            {
                // Already in heap — remove then re-insert with updated key
                heap_remove(heap, i_heap, id, V, &n_heap, pos);
            }
            // If it wasn't in the heap yet, seed its component first
            if (!seeded[cc[v]])
            {
                seeded[cc[v]] = true;
            }
            heap_insert(heap, i_heap, id, V, &n_heap, v);
        }
    }

    free(heap);
    free(i_heap);
    free(id);
    free(cc);
    free(md);
}

// ---------------------------------------------------------------------------
// Greedy coloring
//
// Vertices are colored in decreasing order of p[] (highest p first).
// When vertex u is colored, only already-colored neighbours are considered —
// this is the standard greedy coloring consistent with the ID ordering.
// ---------------------------------------------------------------------------

int *greedy_coloring(uint32_t N, const uint32_t *V, const uint32_t *E,
                     const double *p)
{
    int *color = (int*)malloc(sizeof(int) * N);
    bool *used = (bool*)malloc(sizeof(bool) * (N + 2));

    for (uint32_t i = 0; i < N; i++) color[i] = 0;   // 0 = uncolored

    // Build ordering: descending p[]
    vector<uint32_t> order(N);
    for (uint32_t i = 0; i < N; i++) order[i] = i;
    sort(order.begin(), order.end(),
         [&](uint32_t a, uint32_t b){ return p[a] > p[b]; });

    for (uint32_t u : order)
    {
        // Reset used[]
        for (uint32_t i = 0; i <= N + 1; i++) used[i] = false;

        // Mark colors used by already-colored neighbours only
        for (uint32_t i = V[u]; i < V[u + 1]; i++)
        {
            uint32_t v = E[i];
            if (color[v] != 0)          // v has already been colored
                used[color[v]] = true;
        }

        // Assign smallest available color >= 1
        int c = 1;
        while (used[c]) c++;
        color[u] = c;
    }

    free(used);
    return color;
}

// ---------------------------------------------------------------------------
// Graph class  —  pure 0-based adjacency list
// ---------------------------------------------------------------------------

class Graph
{
public:
    int n;                      // number of vertices (0 … n-1)
    vector<vector<int>> adj;
    int *col;

    Graph(int n) : n(n), adj(n), col(new int[n]())
    {}

    ~Graph() { delete[] col; }

    void addEdge(int u, int v)
    {
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    // Build a 0-based CSR representation.
    // V has n+1 entries; E contains neighbour lists back-to-back.
    void toCSR(uint32_t* &V, uint32_t* &E) const
    {
        V = (uint32_t*)malloc(sizeof(uint32_t) * (n + 1));

        uint32_t total_edges = 0;
        for (int i = 0; i < n; i++)
            total_edges += (uint32_t)adj[i].size();

        E = (uint32_t*)malloc(sizeof(uint32_t) * (total_edges == 0 ? 1 : total_edges));

        V[0] = 0;
        uint32_t edge_idx = 0;
        for (int i = 0; i < n; i++)
        {
            for (int nb : adj[i])
                E[edge_idx++] = (uint32_t)nb;   // already 0-based
            V[i + 1] = edge_idx;
        }
    }
};

// ---------------------------------------------------------------------------
// IDColoring entry point
// ---------------------------------------------------------------------------

int IDColoring(Graph &g)
{
    auto begin = high_resolution_clock::now();

    uint32_t N = (uint32_t)g.n;
    uint32_t *V, *E;
    g.toCSR(V, E);

    double *p = (double*)malloc(sizeof(double) * N);
    incidence_degree_ordering(N, V, E, p);

    int *colors = greedy_coloring(N, V, E, p);

    for (uint32_t i = 0; i < N; i++)
        g.col[i] = colors[i];

    free(V);
    free(E);
    free(p);
    free(colors);

    auto finish = high_resolution_clock::now();
    return (int)duration_cast<microseconds>(finish - begin).count();
}

// ---------------------------------------------------------------------------
// main  —  reads edge list (0-indexed), builds graph, runs ID coloring
// ---------------------------------------------------------------------------

int main(int argc, char *argv[])
{
    if (argc < 2) {
        cerr << "Usage: ./color_algo <input_file>" << endl;
        return 1;
    }

    freopen(argv[1], "r", stdin);
    fast_io;

    // Read edge list (0-indexed)
    vector<pair<int,int>> edges;
    int x, y, max_node = -1;
    while (cin >> x >> y) {
        edges.push_back({x, y});
        max_node = max(max_node, max(x, y));
    }

    if (max_node < 0) {
        cerr << "No edges found." << endl;
        return 1;
    }

    int n = max_node + 1;   // vertices 0 … max_node
    Graph G(n);
    for (auto &e : edges)
        G.addEdge(e.first, e.second);

    auto start    = high_resolution_clock::now();
    int  duration = IDColoring(G);
    auto end      = high_resolution_clock::now();

    int max_color = 0;
    for (int i = 0; i < n; i++)
        if (G.col[i] > max_color) max_color = G.col[i];

    cout << "Chromatic Number: " << max_color << "\n";
    cout << "Time taken (coloring): " << duration << " microseconds\n";
    cout << "Time taken (full):     "
         << duration_cast<microseconds>(end - start).count()
         << " microseconds\n";

    return 0;
}