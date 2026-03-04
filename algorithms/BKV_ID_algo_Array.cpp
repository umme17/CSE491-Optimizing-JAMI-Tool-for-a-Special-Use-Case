#include <iostream>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cstdio>
using namespace std;
using namespace std::chrono;

#define fast_io ios_base::sync_with_stdio(false), cin.tie(NULL);

class Graph
{
public:
    int n;
    vector<vector<int>> adj;
    int *col;

    Graph(int n) : n(n)
    {
        adj.resize(n);
        col = new int[n];

        for (int i = 0; i < n; i++)
            col[i] = 0;
    }

    void addEdge(int u, int v)
    {
        adj[u].push_back(v);
        adj[v].push_back(u);
    }
};

int color(Graph &g)
{
    int n = g.n;
    int *deg = new int[n];
    int *pos = new int[n];
    int *vert = new int[n];
    int *incidence = new int[n];
    int *takenCols = new int[n];

    for (int i = 0; i < n; i++)
    {
        deg[i] = g.adj[i].size();
        incidence[i] = 0;
        takenCols[i] = false;
    }

    int md = *max_element(deg, deg + n);

    int *bin = new int[md + 1];

    for (int i = 0; i < md + 1; i++)
        bin[i] = 0;

    for (int i = 0; i < n; i++)
    {
        bin[deg[i]]++;
    }

    reverse(bin, bin + md + 1);
    int start = 0;
    for (int d = 0; d <= md; d++)
    {
        int num = bin[d];
        bin[d] = start;
        start += num;
    }
    reverse(bin, bin + md + 1);
    for (int v = 0; v < n; v++)
    {
        pos[v] = bin[deg[v]];
        vert[pos[v]] = v;
        bin[deg[v]]++;
    }

    for (int d = 0; d < md + 1; d++)
    {
        bin[d] = 1;
    }

    // incidence[vert[0]] += 1;

    // for (int i = 0; i < n; i++)
    //     cout << vert[i] << ' ';

    // cout << endl;

    // for (int i = 0; i < n; i++)
    //     cout << pos[i] << ' ';

    // cout << endl;

    // for (int i = 1; i < md + 1; i++)
    //     cout << bin[i] << ' ';

    // cout << endl;

    auto begin = high_resolution_clock::now();

    /////////////////////////////////////////////////////////////////////////////////

    for (int i = 0; i < n; i++)
    {
        int v = vert[i];
        // cout << endl
        //      << endl
        //      << endl
        //      << "Vertex Selected: " << v << endl;

        // for (int x = 0; x < md + 1; x++)
        // {
        //     if (bin[x] == i)
        //         bin[x] += 1;
        // }
        int neighborCount = g.adj[v].size();

        if (neighborCount == 0)
        {
            g.col[v] = 1;
            continue;
        }

        for (int u = 0; u < neighborCount; u++)
        {
            int neighbor = g.adj[v][u];

            if (g.col[neighbor] == 0)
            {
                // cout << endl;
                // cout << "Neighbor: " << neighbor;
                incidence[neighbor] += 1;

                if (bin[incidence[neighbor]] <= i)
                    bin[incidence[neighbor]] = i + 1;

                int neighborPos = pos[neighbor];
                int separatorPos = bin[incidence[neighbor]];
                int separator = vert[separatorPos];

                if (neighbor != separator)
                {
                    pos[neighbor] = separatorPos;
                    vert[separatorPos] = neighbor;
                    pos[separator] = neighborPos;
                    vert[neighborPos] = separator;
                }

                bin[incidence[neighbor]] += 1;

                // cout << endl;

                // for (int i = 0; i < n; i++)
                //     cout << vert[i] << ' ';

                // cout << endl;

                // for (int i = 0; i < n; i++)
                //     cout << pos[i] << ' ';

                // cout << endl;
                // for (int i = 1; i < md + 1; i++)
                //     cout << bin[i] << ' ';

                // cout << endl;
            }
            else
            {
                takenCols[g.col[neighbor]] = true;
            }
        }
        int x = 1;
        while (takenCols[x])
            x++;
        g.col[v] = x;
        for (int k = 0; k < neighborCount; k++)
        {
            int u = g.adj[v][k];
            takenCols[g.col[u]] = false;
        }

        // for (int x = 0; x < md + 1; x++)
        // {
        //     if (bin[x] == i)
        //         bin[x] += 1;
        // }

        // for (int i = 1; i < md + 1; i++)
        //     cout << bin[i] << ' ';

        // cout << endl;
    }

    delete[] bin;
    delete[] deg;
    delete[] pos;
    delete[] vert;
    delete[] incidence;
    delete[] takenCols;

    auto finish = high_resolution_clock::now();

    auto duration = duration_cast<microseconds>(finish - begin);

    return duration.count();
}

int main(int argc, char* argv[])
{
    if (argc < 2) {
        cerr << "Usage: ./color_algo <input_file>" << endl;
        return 1;
    }

    freopen(argv[1], "r", stdin);  // Input from command-line argument
    fast_io;

    int x, y, n;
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

    auto start = high_resolution_clock::now();

    auto duration = color(G);

    auto end = high_resolution_clock::now();

    int max = 0;
    for (int i = 1; i <= n; i++)
    {
        if (G.col[i] > max)
            max = G.col[i];
    }
    cout << "Chromatic Number: " << max << endl;

    auto time = duration_cast<microseconds>(end - start);
    cout << "Time taken (coloring): " << duration << " microseconds" << endl;
    cout << "Time taken (full): " << time.count() << " microseconds" << endl;
    cout << endl
         << endl;

    return 0;
}
