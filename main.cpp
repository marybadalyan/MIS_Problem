#include <iostream>
#include <vector>
#include <set>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <numeric>
#include <queue>
#include <climits> // For INT_MAX
#include <iomanip> // For std::setw

// --- Type Aliases ---
using VertexSet = std::vector<int>;
// Standardized Graph representation: Adjacency List where each inner container is a set for O(log k) edge checks.
using AdjacencyList = std::vector<std::set<int>>; 

// Forward declarations
std::vector<std::vector<int>> BronKerbosch(const AdjacencyList& G);
VertexSet MaxIndependentSet(const AdjacencyList& G, const std::set<int>& V_rem);


// --- 1. Helper for Complement Graph Edge Check (Used by Bron-Kerbosch) ---
/**
 * @brief Checks if an edge exists in the original graph G.
 */
bool has_edge(const AdjacencyList& G, int u, int v) {
    if (u < 0 || v < 0 || u >= G.size() || v >= G.size() || u == v) return false;
    return G[u].count(v);
}


// --- 2. Branch & Bound Helper: Max Degree Pivot (General Exact MIS) ---
/**
 * @brief Finds the pivot vertex with the maximum degree within the current candidate set V_rem.
 * @param G: The original static graph.
 * @param V_rem: The current set of candidate vertex IDs (must be a set).
 * @return The ID of the maximum degree vertex.
 */
int chooseMaxDegreePivot_BnB(const AdjacencyList& G, const std::set<int>& V_rem) {
    int max_degree = -1;
    int pivot_v = -1;

    for (int u : V_rem) {
        int current_degree = 0;
        
        // Calculate degree based ONLY on neighbors that are also in V_rem
        for (int neighbor : G[u]) {
            if (V_rem.count(neighbor)) { 
                current_degree++;
            }
        }
        
        if (current_degree > max_degree) {
            max_degree = current_degree;
            pivot_v = u;
        }
    }
    return pivot_v;
}


// --- 3. Exact MIS: Branch and Bound (Recursive) ---
/**
 * @brief Finds the Maximum Independent Set in the subgraph induced by V_rem 
 * using a recursive branch-and-bound approach.
 */
VertexSet MaxIndependentSet(const AdjacencyList& G, const std::set<int>& V_rem) {
    
    if (V_rem.empty()) {
        return {};
    }

    // 2: Choose a vertex v (Max Degree Heuristic)
    int v = chooseMaxDegreePivot_BnB(G, V_rem);
    if (v == -1) return {}; 

    // --- Branch 1: v is NOT in the MaxIS (G - {v}) ---
    std::set<int> V1 = V_rem;
    V1.erase(v);
    VertexSet S1 = MaxIndependentSet(G, V1);

    // --- Branch 2: v IS in the MaxIS (G - N[v]) ---
    
    // Find all vertices in V_rem connected to v (N[v] = {v} U Neighbors(v))
    std::set<int> N_v_set;
    N_v_set.insert(v); // Include v itself
    for (int neighbor : G[v]) {
        if (V_rem.count(neighbor)) {
            N_v_set.insert(neighbor);
        }
    }
    
    // V2 = V_rem \ N[v]
    std::set<int> V2;
    for (int u : V_rem) {
        if (N_v_set.find(u) == N_v_set.end()) { // If u is NOT in N[v]
            V2.insert(u);
        }
    }
    
    // S2 = {v} U MaxIndependentSet(G, V2)
    VertexSet S2_recursive = MaxIndependentSet(G, V2);
    VertexSet S2 = S2_recursive;
    S2.push_back(v); // Add v to the resulting set
    
    // 5-6: Return the largest set
    return (S1.size() >= S2.size()) ? S1 : S2;
}


// --- 4. Approximate MIS: Greedy Algorithm ---
/**
 * @brief Finds a Maximal Independent Set using the Greedy Minimum Degree heuristic.
 */
std::vector<int> GreedyMIS(const AdjacencyList& G) {
    std::vector<int> I; // Maximal Independent Set
    std::set<int> V_rem; // Remaining vertices to consider

    // Initialize V_rem with all vertices
    for (size_t i = 0; i < G.size(); ++i) {
        V_rem.insert(i);
    }

    while (!V_rem.empty()) {
        // 4: Choose a vertex v (Minimum Degree Heuristic)
        int min_degree = INT_MAX;
        int v = -1;
        
        for (int u : V_rem) {
            int degree = 0;
            for (int neighbor : G[u]) {
                if (V_rem.count(neighbor)) { // Efficient set check
                    degree++;
                }
            }
            if (degree < min_degree) {
                min_degree = degree;
                v = u;
            }
        }
        
        if (v == -1) break; 

        // 5: Add v to the independent set
        I.push_back(v);

        // 6: Remove v and its neighbors from V_rem
        V_rem.erase(v);
        for (int neighbor : G[v]) {
            V_rem.erase(neighbor); 
        }
    }

    return I;
}


// --- 5. Bron-Kerbosch Helper: Max Degree Pivot (Max Clique) ---
/**
 * @brief Chooses the pivot vertex (u) from V_rem (P U X) with the maximum 
 * degree within the induced subgraph defined by V_rem.
 */
int chooseMaxDegreePivot_BK(const AdjacencyList& G, const std::set<int>& V_rem) {
    int max_degree = -1;
    int pivot_v = -1;

    for (int u : V_rem) {
        int current_degree = 0;
        for (int neighbor : G[u]) {
            if (V_rem.count(neighbor)) { 
                current_degree++;
            }
        }
        
        if (current_degree > max_degree) {
            max_degree = current_degree;
            pivot_v = u;
        }
    }
    return pivot_v; 
}


// --- 6. BronKerbosch Recursive Function (Max Clique Solver) ---
/**
 * @brief Recursive implementation of Bron-Kerbosch with pivoting.
 */
void BronKerbosch_Recursive(
    std::set<int> R,                        // Current clique (Set R)
    std::set<int> P,                        // Candidate vertices (Set P)
    std::set<int> X,                        // Excluded vertices (Set X)
    const AdjacencyList& G,                 // The graph
    std::vector<std::vector<int>>& cliques   // Output storage
) {
    if (P.empty() && X.empty()) {
        cliques.push_back(std::vector<int>(R.begin(), R.end()));
        return;
    }
    
    // Choose Pivot (Optimization)
    std::set<int> P_union_X = P;
    P_union_X.insert(X.begin(), X.end()); 
    int pivot = chooseMaxDegreePivot_BK(G, P_union_X);

    if (P.empty() && !X.empty()) return;

    const std::set<int>& N_pivot = G[pivot];
    
    // P_diff_N_pivot: The set of vertices in P that are *not* neighbors of the pivot (P \ N(pivot)).
    std::set<int> P_diff_N_pivot;
    for (int v : P) {
        if (N_pivot.find(v) == N_pivot.end()) { 
            P_diff_N_pivot.insert(v);
        }
    }

    for (int v : P_diff_N_pivot) {
        std::set<int> R_new = R;
        R_new.insert(v);

        std::set<int> P_intersect_N_v;
        for (int w : P) {
            if (G[v].count(w)) {
                P_intersect_N_v.insert(w);
            }
        }

        std::set<int> X_intersect_N_v;
        for (int w : X) {
            if (G[v].count(w)) {
                X_intersect_N_v.insert(w);
            }
        }

        BronKerbosch_Recursive(R_new, P_intersect_N_v, X_intersect_N_v, G, cliques);

        // Backtracking: move v from P to X
        P.erase(v);
        X.insert(v);
    }
}

// --- 7. BronKerbosch Main Function ---
/**
 * @brief Finds all maximal cliques in a graph G.
 */
std::vector<std::vector<int>> BronKerbosch(const AdjacencyList& G) {
    int num_vertices = G.size();
    std::set<int> R;
    std::set<int> P;
    for (int i = 0; i < num_vertices; ++i) {
        P.insert(i);
    }
    std::set<int> X;

    std::vector<std::vector<int>> cliques;
    BronKerbosch_Recursive(R, P, X, G, cliques);

    return cliques;
}


// --- 8. Exact MIS: Max Clique on Complement Graph ---
/**
 * @brief Computes a Maximum Independent Set of a graph G by finding the Maximum Clique 
 * in the complement graph (NP-hard for general graphs).
 */
VertexSet MaxIndependentSet_Clique(const AdjacencyList& G) {
    int num_vertices = G.size();

    // 1: Construct the complement graph complement(G)
    AdjacencyList complement_G(num_vertices);
    for (int u = 0; u < num_vertices; ++u) {
        for (int v = u + 1; v < num_vertices; ++v) {
            // Edge exists in complement(G) if NO edge exists in G
            if (!has_edge(G, u, v)) {
                complement_G[u].insert(v);
                complement_G[v].insert(u);
            }
        }
    }
    
    // 2: Call the Bron-Kerbosch algorithm on complement(G)
    std::vector<std::vector<int>> maximal_cliques = BronKerbosch(complement_G);

    // 3-6: Find the maximal clique with the largest size
    VertexSet S_max;
    for (const auto& c : maximal_cliques) {
        if (c.size() > S_max.size()) {
            S_max = c; 
        }
    }

    return S_max;
}


// --- 9. Bipartite Helper: 2-Coloring ---
/**
 * @brief Checks if the graph is bipartite using 2-coloring (BFS).
 */
bool isBipartite(const AdjacencyList& G, std::vector<int>& color) {
    int N = G.size();
    color.assign(N, -1); 
    bool bipartite = true;
    
    for (int start_node = 0; start_node < N; ++start_node) {
        if (color[start_node] == -1) {
            std::queue<int> q;
            q.push(start_node);
            color[start_node] = 0;

            while (!q.empty() && bipartite) {
                int u = q.front();
                q.pop();

                for (int v : G[u]) {
                    if (color[v] == -1) {
                        color[v] = 1 - color[u]; 
                        q.push(v);
                    } else if (color[v] == color[u]) {
                        bipartite = false;
                        break;
                    }
                }
            }
        }
    }
    return bipartite;
}

// --- 10. Bipartite Helper: MBM Augmenting Path DFS ---
/**
 * @brief DFS for finding an augmenting path in the residual graph for MBM.
 */
bool dfs_match(int u, const AdjacencyList& G, std::vector<int>& match, std::vector<bool>& visited) {
    for (int v : G[u]) {
        if (!visited[v]) {
            visited[v] = true;
            if (match[v] < 0 || dfs_match(match[v], G, match, visited)) {
                match[v] = u;
                return true;
            }
        }
    }
    return false;
}


// --- 11. Exact MIS: Kőnig's Theorem (Bipartite Case) ---
/**
 * @brief Computes the Maximum Independent Set for a Bipartite Graph using Kőnig's Theorem.
 */
VertexSet MaxIndependentSet_Koning(const AdjacencyList& G, const std::vector<int>& B_color) {
    int N = G.size();
    if (N == 0) return {};

    // 1. Setup Maximum Bipartite Matching (MBM)
    std::vector<int> match(N, -1); 
    
    for (int u = 0; u < N; ++u) {
        if (B_color[u] == 0) {
            std::vector<bool> visited(N, false);
            dfs_match(u, G, match, visited);
        }
    }

    // 2. Find the set T of reachable vertices via alternating paths from UNMATCHED L vertices.
    std::vector<bool> T(N, false); 
    std::queue<int> q;

    // Start BFS from all unmatched vertices in the Left Partition (L, Color 0)
    for (int u = 0; u < N; ++u) {
        if (B_color[u] == 0) { 
            bool is_matched = false;
            for(int v_neighbor : G[u]) {
                if (match[v_neighbor] == u) {
                    is_matched = true;
                    break;
                }
            }
            if (!is_matched) {
                q.push(u);
                T[u] = true;
            }
        }
    }

    // BFS to find the set T of reachable vertices (Alternating Path Traversal)
    while(!q.empty()) {
        int u = q.front();
        q.pop();

        for(int v : G[u]) {
            if (B_color[u] == 0 && B_color[v] == 1) { // L -> R edge
                // Rule 1: L -> R traversal MUST use an UNMATCHED edge (u, v).
                if (match[v] != u && !T[v]) {
                    T[v] = true;
                    
                    // Rule 2: R -> L traversal MUST use the MATCHED edge (v, match[v]).
                    int w = match[v]; 
                    if (w != -1 && !T[w]) { 
                        T[w] = true;
                        q.push(w); // Push the L vertex back onto the queue
                    }
                }
            }
        }
    }
    
    // 3. Construct the Minimum Vertex Cover (MVC)
    // MVC = (L \ T) U (R \cap T)
    std::vector<bool> is_in_mvc(N, false);
    
    for (int i = 0; i < N; ++i) {
        if (B_color[i] == 0) { // Left side (L, Color 0)
            if (!T[i]) { // L \ T: Vertices in L that are NOT reachable
                is_in_mvc[i] = true;
            }
        } else { // Right side (R, Color 1)
            if (T[i]) { // R \cap T: Vertices in R that ARE reachable
                is_in_mvc[i] = true;
            }
        }
    }

    // 4. Maximum Independent Set (MIS) = V \ MVC
    VertexSet MIS;
    for (int i = 0; i < N; ++i) {
        if (!is_in_mvc[i]) {
            MIS.push_back(i);
        }
    }
    return MIS;
}

// --- Helper for Pretty Printing ---
void print_vertex_set(const VertexSet& s) {
    std::cout << "{";
    for (size_t i = 0; i < s.size(); ++i) {
        std::cout << s[i] << (i < s.size() - 1 ? ", " : "");
    }
    std::cout << "}";
}


// --- 12. Combined Example Run Function ---
void runAllTests() {
    const int R = 4; // Rows
    const int C = 5; // Columns
    const int N = R * C; // Total vertices: 20
    
    AdjacencyList G(N);
    
    // --- CONSTRUCT THE 4x5 GRID GRAPH ---
    // Edges exist between adjacent cells (up, down, left, right).
    // The mapping from (r, c) to vertex index v is: v = r * C + c
    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            int u = r * C + c;

            // Check up (r-1, c)
            if (r > 0) {
                int v = (r - 1) * C + c;
                G[u].insert(v);
            }
            // Check down (r+1, c)
            if (r < R - 1) {
                int v = (r + 1) * C + c;
                G[u].insert(v);
            }
            // Check left (r, c-1)
            if (c > 0) {
                int v = r * C + (c - 1);
                G[u].insert(v);
            }
            // Check right (r, c+1)
            if (c < C - 1) {
                int v = r * C + (c + 1);
                G[u].insert(v);
            }
        }
    }
    
    // --- CALCULATE EXPECTED SIZE ---
    // A Grid Graph RxC is Bipartite. Max Independent Set size = ceil(N / 2) = ceil(20 / 2) = 10.
    int expected_size = (N + 1) / 2; 

    std::cout << "--- Grid Graph " << R << "x" << C << " Solver (N=" << N << ") ---" << std::endl;
    std::cout << "Expected Max Independent Set Size: " << expected_size << std::endl;
    std::cout << std::string(80, '-') << std::endl;
    
    // --- Storage for Results ---
    struct TestResult {
        std::string name;
        long long duration;
        VertexSet result;
        bool is_exact;
    };
    std::vector<TestResult> results;
    
    // Initial set of vertices for Branch & Bound
    std::set<int> V_initial;
    for (int i = 0; i < N; ++i) {
        V_initial.insert(i);
    }
    
    // --- Bipartite Check (Needed for Kőnig's) ---
    std::vector<int> color;
    bool bipartite = isBipartite(G, color);

    
    // ====================================================================
    // 1. Exact MIS: Branch and Bound 
    // ====================================================================
    auto start_bnb = std::chrono::high_resolution_clock::now(); 
    VertexSet result_bnb = MaxIndependentSet(G, V_initial);
    auto stop_bnb = std::chrono::high_resolution_clock::now();
    auto duration_bnb = std::chrono::duration_cast<std::chrono::microseconds>(stop_bnb - start_bnb).count();
    results.push_back({"BnB (General)", duration_bnb, result_bnb, true});


    // ====================================================================
    // 2. Approximate MIS: Greedy Algorithm
    // ====================================================================
    auto start_greedy = std::chrono::high_resolution_clock::now(); 
    VertexSet result_greedy = GreedyMIS(G); // Returns vector<int>
    auto stop_greedy = std::chrono::high_resolution_clock::now();
    auto duration_greedy = std::chrono::duration_cast<std::chrono::microseconds>(stop_greedy - start_greedy).count();
    results.push_back({"Greedy (Approx)", duration_greedy, result_greedy, false});


    // ====================================================================
    // 3. Exact MIS: Kőnig's Theorem (If Bipartite)
    // ====================================================================
    if (bipartite) {
        auto start_konig = std::chrono::high_resolution_clock::now(); 
        VertexSet result_konig = MaxIndependentSet_Koning(G, color);
        auto stop_konig = std::chrono::high_resolution_clock::now();
        auto duration_konig = std::chrono::duration_cast<std::chrono::microseconds>(stop_konig - start_konig).count();
        results.push_back({"Kőnig (Bipartite)", duration_konig, result_konig, true});
    }


    // ====================================================================
    // 4. Exact MIS: Bron-Kerbosch on Complement Graph
    // ====================================================================
    auto start_general = std::chrono::high_resolution_clock::now(); 
    VertexSet result_general = MaxIndependentSet_Clique(G);
    auto stop_general = std::chrono::high_resolution_clock::now();
    auto duration_general = std::chrono::duration_cast<std::chrono::microseconds>(stop_general - start_general).count();
    results.push_back({"BK (Max Clique)", duration_general, result_general, true});


    // ====================================================================
    // --- PRINT RESULTS TABLE ---
    // ====================================================================
    std::cout << std::left << std::setw(20) << "Algorithm" 
              << std::setw(15) << "Type" 
              << std::setw(10) << "Size" 
              << std::setw(15) << "Time (µs)" 
              << "MIS Set" << std::endl;
    std::cout << std::string(80, '-') << std::endl;

    for (const auto& res : results) {
        std::cout << std::left << std::setw(20) << res.name
                  << std::setw(15) << (res.is_exact ? "Exact" : "Approximate")
                  << std::setw(10) << res.result.size()
                  << std::setw(15) << res.duration;
        print_vertex_set(res.result);
        std::cout << std::endl;
    }
    std::cout << std::string(80, '-') << std::endl;
}

// Main function to run the example
int main() {
    runAllTests();
    return 0;
}