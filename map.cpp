#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <utility>
#include <chrono>
#include <climits>
#include <cmath>
#include <iomanip>
#include <algorithm>

using namespace std;

struct Edge {
    int u, v, w;
};

// READING FILE IN BOTH FORMATS
vector<Edge> readFile(string fileName, int& numVertices, vector<string>& vertexNames) {
    ifstream file(fileName);
    vector<Edge> edges;
    if (!file.is_open()) {
        cerr << "Error: Could not open " << fileName << endl;
        numVertices = 0;
        return edges;
    }

    string firstWord;
    file >> firstWord;

    if (firstWord == "directed") { // canada.txt format
        string lineWord;
        while (file >> lineWord) {
            if (lineWord == "vertex") {
                file >> lineWord;
                vertexNames.push_back(lineWord);
            } else if (lineWord == "edge") {
                string uStr, vStr;
                int weight;
                file >> uStr >> vStr >> weight;
                int uIdx = -1, vIdx = -1;
                for (int i = 0; i < (int)vertexNames.size(); i++) {
                    if (vertexNames[i] == uStr) uIdx = i;
                    if (vertexNames[i] == vStr) vIdx = i;
                }
                if (uIdx != -1 && vIdx != -1) edges.push_back({uIdx, vIdx, weight});
            }
        }
        numVertices = vertexNames.size();
    } else { // input-graph.txt format
        numVertices = stoi(firstWord);
        int numEdges; file >> numEdges;
        vector<pair<int, int>> coords;
        for (int i = 0; i < numVertices; i++) {
            string vName; int x, y;
            file >> vName >> x >> y;
            vertexNames.push_back(vName);
            coords.push_back({x, y});
        }
        int u, v;
        while (file >> u >> v) {
            long long dx = (long long)coords[v].first - coords[u].first;
            long long dy = (long long)coords[v].second - coords[u].second;
            int dist = static_cast<int>(sqrt((dx * dx) + (dy * dy)));
            edges.push_back({u, v, dist});
            edges.push_back({v, u, dist}); 
        }
    }
    file.close();
    return edges;
}

// ADJACENCY MATRIX IMPLEMENTATION
double dijkstraMatrix(int n, const vector<vector<int>>& matrix, int s, int t, vector<int>& path, int& totalDist) {
    auto start = chrono::steady_clock::now();
    vector<int> dist(n, INT_MAX);
    vector<int> prev(n, -1);
    vector<bool> visited(n, false);
    dist[s] = 0;

    for (int i = 0; i < n; i++) {
        int u = -1;
        for (int j = 0; j < n; j++) {
            if (!visited[j] && (u == -1 || dist[j] < dist[u])) u = j;
        }
        if (u == -1 || dist[u] == INT_MAX) break;
        visited[u] = true;
        for (int v = 0; v < n; v++) {
            if (matrix[u][v] > 0 && dist[u] + matrix[u][v] < dist[v]) {
                dist[v] = dist[u] + matrix[u][v];
                prev[v] = u;
            }
        }
    }
    totalDist = dist[t];
    if (totalDist != INT_MAX) {
        for (int curr = t; curr != -1; curr = prev[curr]) path.push_back(curr);
        reverse(path.begin(), path.end());
    }
    auto end = chrono::steady_clock::now();
    return chrono::duration<double, milli>(end - start).count();
}

// ADJACENCY LIST IMPLEMENTATION
double dijkstraList(int n, const vector<vector<pair<int, int>>>& adj, int s, int t, vector<int>& path, int& totalDist) {
    auto start = chrono::steady_clock::now();
    vector<int> dist(n, INT_MAX);
    vector<int> prev(n, -1);
    dist[s] = 0;
    vector<pair<int, int>> pq = {{s, 0}};

    while (!pq.empty()) {
        int best = 0;
        for (int i = 1; i < (int)pq.size(); i++) if (pq[i].second < pq[best].second) best = i;
        int u = pq[best].first;
        pq.erase(pq.begin() + best);
        for (auto& edge : adj[u]) {
            if (dist[u] != INT_MAX && dist[u] + edge.second < dist[edge.first]) {
                dist[edge.first] = dist[u] + edge.second;
                prev[edge.first] = u;
                pq.push_back({edge.first, dist[edge.first]});
            }
        }
    }
    totalDist = dist[t];
    if (totalDist != INT_MAX) {
        for (int curr = t; curr != -1; curr = prev[curr]) path.push_back(curr);
        reverse(path.begin(), path.end());
    }
    auto end = chrono::steady_clock::now();
    return chrono::duration<double, milli>(end - start).count();
}

int main() {
    string filename;
    cout << "Enter filename (name.txt): ";
    cin >> filename;

    int n = 0;
    vector<string> vertexNames;
    vector<Edge> edges = readFile(filename, n, vertexNames);
    if (n == 0) return 1;

    vector<vector<int>> matrix(n, vector<int>(n, 0));
    vector<vector<pair<int, int>>> adj(n);
    for (auto& e : edges) {
        matrix[e.u][e.v] = e.w;
        adj[e.u].push_back({e.v, e.w});
    }

    // display matrix
    cout << "\nVertex List:\n";
    for (int i = 0; i < n; i++) cout << i << ": " << vertexNames[i] << endl;

    cout << "\nAdjacency Matrix Weights:\n";
    int colWidth = 12; 
    cout << "     "; 
    for (int i = 0; i < n; i++) cout << setw(colWidth) << i;
    cout << "\n     " << string(n * colWidth, '-') << endl;

    for (int i = 0; i < n; i++) {
        cout << setw(3) << i << " |";
        for (int j = 0; j < n; j++) {
            cout << setw(colWidth) << matrix[i][j];
        }
        cout << endl;
    }

    int s, t;
    double totalMatrixTime = 0, totalListTime = 0;

    // loop for adjacency matrix
    cout << "\n--- ADJACENCY MATRIX ---\n";

    while (true) {
        cout << "Enter next source and destination (\"-1 -1\" to continue): ";
        cin >> s >> t;
        if (s == -1 && t == -1) break;
        
        vector<int> path; int dist;
        double ms = dijkstraMatrix(n, matrix, s, t, path, dist);
        totalMatrixTime += ms;
        
        if (dist == INT_MAX) cout << "No path found." << endl;
        else {
            cout << "Distance: " << dist << "\nPath: ";
            for (int i = 0; i < (int)path.size(); i++) cout << path[i] << (i == (int)path.size() - 1 ? "" : " -> ");
            cout << "\nTime: " << ms << " ms\n" << endl;
        }
    }

    // loop for adjacency list
    cout << "\n--- ADJACENCY LIST  ---\n";

    while (true) {
        cout << "Enter next source and destination (\"-1 -1\" to continue): ";
        cin >> s >> t;
        if (s == -1 && t == -1) break;
        
        vector<int> path; int dist;
        double ms = dijkstraList(n, adj, s, t, path, dist);
        totalListTime += ms;
        
        if (dist == INT_MAX) cout << "No path found." << endl;
        else {
            cout << "Distance: " << dist << "\nPath: ";
            for (int i = 0; i < (int)path.size(); i++) cout << path[i] << (i == (int)path.size() - 1 ? "" : " -> ");
            cout << "\nTime: " << ms << " ms\n" << endl;
        }
    }

    // time comparison
    cout << fixed << setprecision(4);
    cout << "\n--- PERFORMANCE COMPARISON ---\n";
    cout << "Total Time for Matrix Dijkstra: " << totalMatrixTime << " ms" << endl;
    cout << "Total Time for List Dijkstra: " << totalListTime << " ms" << endl;

    cout << "\n";

    if (totalMatrixTime > totalListTime) 
        cout << "CONCLUSION: Adjacency List was faster by " << (totalMatrixTime - totalListTime) << " ms" << endl;
    else if (totalListTime > totalMatrixTime) 
        cout << "CONCLUSION: Adjacency Matrix was faster by " << (totalListTime - totalMatrixTime) << " ms" << endl;
    else 
        cout << "CONCLUSION: Both implementations were equally fast" << endl;

    cout << "\n";

    return 0;
}