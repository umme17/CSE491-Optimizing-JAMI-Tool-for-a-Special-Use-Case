#include <cstring>
#include <string>
#include <climits>
#include <fstream>
#include <iostream>
#include <vector>
#include <time.h>
#include <iomanip>
#include <algorithm>
#include <tuple>
#include <set>
#include <unordered_set>
#include <cstdlib>
#include <random>
using namespace std;

//Global Variables-----------------------------------------------------------------------
unsigned long long numConfChecks;
int verbose;

//Struct used for holding the graph------------------------------------------------------
struct Graph {
	int n = 0;
	int m = 0;
	int maxDeg = 0;
	vector<vector<int>> AList;
	vector<int> deg;
};

//Struct used in conjunction with sorting by degree--------------------------------------
struct degItem {
	int deg;
	int vertex;
};
struct maxDeg {
	bool operator() (const degItem& lhs, const degItem& rhs) const {
		//Compares two degItems by degree, then vertex label
		numConfChecks += 2;
		if (lhs.deg > rhs.deg) return true;
		numConfChecks += 2;
		if (lhs.deg < rhs.deg) return false;
		//if we are here we know that lhs.deg == rhs.deg. Our choice can be arbitrary
		if (lhs.vertex > rhs.vertex) return true;
		else return false;
	}
};

//Struct used in conjunction with the DSatur priority queue-------------------------------
struct satItem {
	int sat;
	int deg;
	int vertex;
};
struct maxSat {
	bool operator() (const satItem& lhs, const satItem& rhs) const {
		//Compares two satItems sat deg, then degree, then vertex label
		numConfChecks += 2;
		if (lhs.sat > rhs.sat) return true;
		numConfChecks += 2;
		if (lhs.sat < rhs.sat) return false;
		//if we are we know that lhs.sat == rhs.sat
		numConfChecks += 2;
		if (lhs.deg > rhs.deg) return true;
		numConfChecks += 2;
		if (lhs.deg < rhs.deg) return false;
		//if we are here we know that lhs.sat == rhs.sat and lhs.deg == rhs.deg. Our choice can be arbitrary
		if (lhs.vertex > rhs.vertex) return true;
		else return false;
	}
};

//Procedures used by all algorithms------------------------------------------------------
void logAndExit(string s) {
	//Writes message s to screen and log file and then exits the program
	ofstream resultsLog("resultsLog.log", ios::app);
	resultsLog << s;
	cout << s;
	resultsLog.close();
	exit(1);
}
Graph readInputFile() {

	Graph G;

	int cnt = 0, x, y;
	vector<pair<int, int>> edges;
	int max_node = 0;

	while (cin >> x >> y) {
		edges.push_back({x, y});
		max_node = max(max_node, max(x, y));
	}

	G.n = max_node + 1;
	G.deg.clear();
	G.AList.clear();
	G.deg.resize(G.n, 0);
	G.AList.resize(G.n, vector<int>());

	for (auto& e : edges) {
		G.AList[e.first].push_back(e.second);
		G.AList[e.second].push_back(e.first);
		G.deg[e.first]++;
		G.deg[e.second]++;
		cnt++;
	}
	G.m = cnt;
	G.maxDeg = *max_element(G.deg.begin(), G.deg.end());
	return(G);
}
void prettyPrintSolution(vector<vector<int>>& S) {
	int i, count = 0, col;
	cout << "\n\n";
	for (col = 0; col < S.size(); col++) {
		cout << "C-" << col << "\t= {";
		if (S[col].size() == 0) cout << "empty}\n";
		else {
			for (i = 0; i < S[col].size() - 1; i++) cout << S[col][i] << ", ";
			cout << S[col][S[col].size() - 1] << "}\n";
			count = count + S[col].size();
		}
	}
	cout << "Total Number of Nodes = " << count << endl;
}

//Functions for Greedy and DSatur Algorithm----------------------------------------------
int getFirstFeasCol(Graph& G, int v, vector<int>& c, vector<bool>& used) {
	int i;
	for (int u : G.AList[v]) {
		if (c[u] != -1) used[c[u]] = true;
	}
	for (i = 0; i < used.size(); i++) {
		if (used[i] == false) break;
	}
	for (int u : G.AList[v]) {
		if (c[u] != -1) used[c[u]] = false;
	}
	numConfChecks += G.deg[v] + G.deg[v];
	return i;
}
vector<int> greedycol(Graph& G, bool sortByDegree) {
	int i;
	vector<bool> used(G.maxDeg + 1, false);
	vector<int> c(G.n, -1), perm;
	if (sortByDegree) {
		//Sort vertices by degree in O(n lg n) time
		set<degItem, maxDeg> L;
		numConfChecks += G.n;
		for (i = 0; i < G.n; i++) L.insert({ G.deg[i], i });
		for (degItem el : L) perm.push_back(el.vertex);
	}
	else {
		//Shuffle the vertices in O(n) time
		for (i = 0; i < G.n; i++) perm.push_back(i);
		shuffle(perm.begin(), perm.end(), default_random_engine(42));
	}
	//Do the greedy algorithm using perm
	for (int v : perm) {
		i = getFirstFeasCol(G, v, c, used);
		c[v] = i;
	}
	return c;
}
//Main algorithm-------------------------------------------------------------------------
int main(int argc, char* argv[]) {

	// Handle command line arguments
	if (argc > 1) {
		freopen(argv[1], "r", stdin);
	}

	Graph G;
	G = readInputFile();
	//Set Random Seed and start the timer
	srand(42);
	clock_t runStart = clock();

	//Carry out the chosen algorithm
	vector<int> c;

	c = greedycol(G,false);

	//Stop the timer.
	clock_t runEnd = clock();
	int duration = (int)(((runEnd - runStart) / double(CLOCKS_PER_SEC)) * 1000000); // Convert to microseconds

	int k = *max_element(c.begin(), c.end()) + 1;
	
	// Output in the expected format
	cout << "Chromatic Number: " << k << endl;
	cout << "Time taken (coloring): " << duration << " microseconds" << endl;
	cout << "Time taken (full): " << duration << " microseconds" << endl;
	
	// Optional: still show the detailed solution
	vector<vector<int>> S(k, vector<int>());
	for (int i = 0; i < G.n; i++) S[c[i]].push_back(i);
	prettyPrintSolution(S);

	return(0);
}