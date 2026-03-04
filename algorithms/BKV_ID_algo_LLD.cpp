#include <iostream>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cstdio>
using namespace std;
using namespace std::chrono;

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

class DoublyLinkedList
{
public:
    // Node structure
    struct Node
    {
        int data;
        Node *next; // Pointer to the next node
        Node *prev; // Pointer to the previous node
    };

private:
    Node *head; // Pointer to the head of the list

public:
    // Constructor
    DoublyLinkedList()
    {
        head = nullptr; // Initialize head to nullptr
    }

    // Destructor
    ~DoublyLinkedList()
    {
        while (head != nullptr)
        {
            deleteFront();
        }
    }

    // Insert a node at the front of the list
    void insertFront(int data)
    {
        Node *newNode = new Node();
        newNode->data = data;
        newNode->next = head;
        newNode->prev = nullptr;

        if (head != nullptr)
            head->prev = newNode;

        head = newNode;
    }

    // Insert a node after a given node
    void insertAfter(Node *prevNode, int data)
    {
        if (prevNode == nullptr)
            return;

        Node *newNode = new Node();
        newNode->data = data;

        newNode->next = prevNode->next;
        prevNode->next = newNode;
        newNode->prev = prevNode;

        if (newNode->next != nullptr)
            newNode->next->prev = newNode;
    }

    // Node *selectNode(Node *currentNode)
    // {
    //     return currentNode;
    // }

    Node *getPreviousNode(Node *node)
    {
        if (node == nullptr || node->prev == nullptr)
            return nullptr; // No previous node exists

        return node->prev;
    }

    // // Get the address of the next node
    // Node *getNextNode(Node *node)
    // {
    //     if (node == nullptr || node->next == nullptr)
    //         return nullptr; // No next node exists

    //     return node->next;
    // }

    // Insert a node before a given node
    void insertBefore(Node *nextNode, int data)
    {
        if (nextNode == nullptr)
            return;

        Node *newNode = new Node();
        newNode->data = data;
        newNode->next = nextNode;
        newNode->prev = nextNode->prev;

        if (nextNode->prev != nullptr)
            nextNode->prev->next = newNode;
        else
            head = newNode; // If inserting before the head, update the head pointer

        nextNode->prev = newNode;
    }

    // Delete the front node
    void deleteFront()
    {
        if (head == nullptr)
            return;

        Node *temp = head;

        // If there is only one node in the list
        if (head->next == nullptr)
            head = nullptr; // Update head to nullptr after deletion
        else
        {
            head = head->next; // Move head to the next node
            head->prev = nullptr;
        }

        delete temp;
        temp = nullptr;
    }

    // Delete a specific node
    void deleteNode(Node *del)
    {
        if (head == nullptr || del == nullptr)
            return;

        if (head == del)
            head = del->next;

        if (del->next != nullptr)
            del->next->prev = del->prev;

        if (del->prev != nullptr)
            del->prev->next = del->next;

        delete del;
        del = nullptr;
    }

    // Traverse the list forward
    void traverseForward()
    {
        Node *temp = head;
        while (temp != nullptr)
        {
            cout << temp->data << " ";
            temp = temp->next;
        }
        cout << endl;
    }

    Node *getHead()
    {
        return head;
    }
};

#define fast_io ios_base::sync_with_stdio(false), cin.tie(NULL);

int color(Graph &g)
{
    int n = g.n;
    int maxSat = 0;
    int *deg = new int[n];
    int *pos = new int[n];
    int *vert = new int[n];
    DoublyLinkedList vertexList;
    DoublyLinkedList::Node **nodeLocator = new DoublyLinkedList::Node *[n];
    DoublyLinkedList::Node **guideNode = new DoublyLinkedList::Node *[n];
    int *incidence = new int[n];
    int *takenCols = new int[n];

    for (int j = 0; j < n; j++)
    {
        deg[j] = g.adj[j].size();
        takenCols[j] = false;
        incidence[j] = 0;
    }

    int md = *max_element(deg, deg + n);

    int *bin = new int[md + 1];

    for (int i = 0; i < md + 1; i++)
        bin[i] = 0;

    for (int i = 0; i < n; i++)
        bin[deg[i]]++;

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

    vertexList.insertFront(-1);
    guideNode[0] = vertexList.getHead();

    for (int i = n - 1; i >= 0; i--)
    {
        vertexList.insertFront(vert[i]);
        nodeLocator[vert[i]] = vertexList.getHead();
    }

    auto begin = high_resolution_clock::now();

    while (vertexList.getHead() != nullptr)
    {
        if (vertexList.getHead()->data == -1)
        {
            maxSat -= 1;
            vertexList.deleteNode(vertexList.getHead());
            continue;
        }

        int v = vertexList.getHead()->data;

        // cout << "Vertex Selected: " << v << endl;

        vertexList.deleteFront();

        if (g.adj[v].size() == 0)
        {
            g.col[v] = 1;
            continue;
        }
        for (int i = 0; i < g.adj[v].size(); i++)
        {
            int neighbor = g.adj[v][i];

            if (g.col[neighbor] == 0)
            {
                incidence[neighbor] += 1;
                int currentSat = incidence[neighbor];
                vertexList.deleteNode(nodeLocator[neighbor]);

                if (currentSat > maxSat)
                {
                    maxSat = currentSat;
                    vertexList.insertFront(-1);
                    guideNode[currentSat] = vertexList.getHead();
                    vertexList.insertFront(neighbor);
                    nodeLocator[neighbor] = vertexList.getHead();
                }
                else
                {
                    vertexList.insertBefore(guideNode[currentSat], neighbor);
                    nodeLocator[neighbor] = vertexList.getPreviousNode(guideNode[currentSat]);
                }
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
        for (int k = 0; k < g.adj[v].size(); k++)
        {
            int u = g.adj[v][k];
            takenCols[g.col[u]] = false;
        }
    }

    delete[] incidence;
    delete[] takenCols;
    delete[] nodeLocator;
    delete[] guideNode;
    delete[] bin;
    delete[] deg;
    delete[] pos;
    delete[] vert;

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

    // fclose(stdin);  // Close the input stream after finishing
    // fclose(stdout); // Close the output stream after finishing

    return 0;
}




