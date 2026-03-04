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

//Functions for RLF Algorithm------------------------------------------------------------
void populateNeighbourArrays(Graph& G, unordered_set<int>& X, vector<int>& NInX, vector<int>& NInY) {
	for (int u : X) {
		NInX[u] = 0;
		NInY[u] = 0;
	}
	for (int u : X) {
		numConfChecks += G.deg[u];
		for (int v : G.AList[u]) {
			if (X.count(v) == 1) NInX[u]++;
		}
	}
}
int chooseFirstVertex(unordered_set<int>& X, vector<int>& NInX) {
	//Select the vertex in (non-empty) X that has the maximum number of neighbours in X
	int v = -1, max = -1;
	for (int u : X) {
		if (NInX[u] > max) {
			max = NInX[u];
			v = u;
		}
	}
	return v;
}
int chooseNextVertex(unordered_set<int>& X, vector<int>& NInY, vector<int>& NInX) {
	//Select vertex in (non-empty) X with max neighbours in Y; break ties according to minimum neighbours within X
	int v = -1, max = -1, min = INT_MAX;
	for (int u : X) {
		if ((NInY[u] > max) || (NInY[u] == max && NInX[u] < min)) {
			max = NInY[u];
			min = NInX[u];
			v = u;
		}
	}
	return(v);
}
void updateSetsAndDegrees(Graph& G, unordered_set<int>& X, unordered_set<int>& Y, vector<int>& NInX, vector<int>& NInY, unordered_set<int>& D2, vector<int>& c, int u) {
	//Remove u from X (it is now coloured) 
	X.erase(u);
	//Move all uncoloured neighbours of u from X to Y
	numConfChecks += G.deg[u];
	for (int v : G.AList[u]) {
		if (c[v] == -1) {
			X.erase(v);
			Y.insert(v);
		}
	}
	//The remaining parts of this procedure now recalculate the contets of NinX and NinY. First calculate a set D2 of all uncoloured vertites within distance two of u.
	D2.clear();
	numConfChecks += G.deg[u];
	for (int v : G.AList[u]) {
		if (c[v] == -1) {
			D2.insert(v);
			numConfChecks += G.deg[v];
			for (int w : G.AList[v]) {
				if (c[w] == -1) {
					D2.insert(w);
				}
			}
		}
	}
	//For each vertex v in D2, now recalculate the number of (uncoloured) neighbours in X and Y
	for (int v : D2) {
		NInX[v] = 0;
		NInY[v] = 0;
		numConfChecks += G.deg[v];
		for (int w : G.AList[v]) {
			if (c[w] == -1) {
				if (X.count(w) == 1) NInX[v]++;
				else if (Y.count(w) == 1) NInY[v]++;
			}
		}
	}
}
vector<int> RLF(Graph& G) {
	vector<int> NInX(G.n), NInY(G.n), c(G.n, -1);
	unordered_set<int> X, Y, D2;
	for (int v = 0; v < G.n; v++) X.insert(v);
	int u, i = 0;
	while (!X.empty()) {
		//Constructing colour class i. First calculate the contents of the neighbours arrays, then colour the vertex u in X that has the most neighbours in X
		populateNeighbourArrays(G, X, NInX, NInY);
		u = chooseFirstVertex(X, NInX);
		c[u] = i;
		updateSetsAndDegrees(G, X, Y, NInX, NInY, D2, c, u);
		while (!X.empty()) {
			//Colour the vertex u in X that has the largest number of neighbours in Y. Break ties according to the minimum neighbours within X
			u = chooseNextVertex(X, NInY, NInX);
			c[u] = i;
			updateSetsAndDegrees(G, X, Y, NInX, NInY, D2, c, u);
		}
		//Have finished constructing colour i
		X.swap(Y);
		i++;
	}
	return c;
}

//Main algorithm-------------------------------------------------------------------------
int main() {


	Graph G;
	G = readInputFile();
	//Set Random Seed and start the timer
	srand(42);
	clock_t runStart = clock();

	//Carry out the chosen algorithm
	vector<int> c;

	c = RLF(G);

	//Stop the timer.
	int duration = (int)(((clock() - runStart) / double(CLOCKS_PER_SEC)) * 1000);

	int k = *max_element(c.begin(), c.end()) + 1;
	cout << " total color needed "  << k << endl;
	vector<vector<int>> S(k, vector<int>());
	for (int i = 0; i < G.n; i++) S[c[i]].push_back(i);
	prettyPrintSolution(S);

	return(0);
}





