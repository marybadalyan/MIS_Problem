## Maximum Independent Set (MIS) Algorithm Comparison

The Maximum Independent Set (MIS) problem is a cornerstone of graph theory, aiming to find the largest subset of vertices in a graph such that no two vertices in the subset are connected by an edge. This project implements and compares four distinct algorithms—exact and approximate—for solving the MIS problem on a complex 4x5 Grid Graph (N=20).

### I. Mathematical Background and Algorithms

The key distinction is between a Maximal Independent Set (which cannot be extended) and the Maximum Independent Set (MaxIS) (the largest possible size).

### 1. Recursive Branching (Max IS) - Exact

This method uses a Branch-and-Bound approach to explore the entire search space.

Mathematical Explanation

For any graph G = (V, E) and chosen vertex v E V, the size of the Maximum Independent Set, a(G), is determined by two possibilities:

a(G) = max { a(G - {v}), 1 + a(G - N[v])}

v E MaxIS: We look for the MaxIS in the subgraph G' = G - {v}.

v E MaxIS: We include v and must exclude its neighbors N(v), looking for the MaxIS in G'' = G - N[v].

Pruning Heuristic (Max Degree): Choosing the vertex v with the maximum degree at each step is the best pruning strategy. It maximizes the number of excluded vertices (|N[v]|), rapidly shrinking the search space in the second branch (1 + a(G - N[v])).

### 2. Greedy Algorithm (Maximal IS) - Approximate

This fast algorithm finds a Maximal Independent Set, but does not guarantee the Maximum size.

Mathematical Explanation

The algorithm iteratively selects a vertex v to include in the independent set I. All neighbors N(v) must then be removed from the candidate set (Vrem).

I = I U {v} and Vrem = Vrem \ ({v} U N(v))

Heuristic (Min Degree): By selecting the vertex v with the minimum degree in Vrem, the algorithm minimizes the number of forced removals. This maximizes the number of options left in Vrem for future steps, increasing the chance of finding a larger set (though still not guaranteed to be optimal).

### 3. Transformation to Maximum Clique (Complement Graph) - Exact

The MIS problem on graph G is equivalent to the Maximum Clique Problem (MCP) on the complement graph, G.

Mathematical Explanation

Let G = (V, E), where E = {(u, v) | (u, v) E E }.

A set S E V is an Independent Set in G if and only if it is a Clique in G.

a(G) = w(G)

The Bron-Kerbosch algorithm is used to find all maximal cliques w(G), and the largest among them yields the MaxIS, a(G).

Bron-Kerbosch Algorithm

The algorithm recursively partitions vertices into three disjoint sets:

R: Resulting clique (being built).

P: Potential candidates for extending R.

X: Excluded vertices (processed or already covered).

Optimization (Pivoting): By selecting a pivot vertex u E P U X, the algorithm avoids redundant branching by only iterating over vertices in P that are non-neighbors of u (P \ N(u)).

### 4. Special Case: Bipartite Graphs (Kőnig's Theorem) - Exact

While MIS is NP-hard for general graphs, it can be solved in polynomial time for Bipartite Graphs. A Grid Graph is Bipartite.

Mathematical Explanation

Kőnig's Theorem relates three concepts in a bipartite graph G:

Maximum Matching (m(G)): Max set of edges sharing no vertex.

Minimum Vertex Cover (t(G)): Min set of vertices covering all edges.

m(G) = t(G)

The MIS size is then found via the universal relation:

a(G) = |V| - t(G) which, for bipartite graphs, is a(G) = |V| - m(G)

The algorithm finds the Maximum Bipartite Matching (MBM) using augmenting paths and then constructs the Minimum Vertex Cover (MVC) based on the set of reachable vertices (Z) from unmatched nodes in the left partition (L).

MVC = (L \ Z) U (R n Z) and MIS = V \ MVC

### II. Project Files and Execution

File Structure MIS_Problem    

main.cpp: C++ implementation of all four algorithms, including graph creation for the 4 x 5 Grid and comparative tabular output.

CMakeLists.txt: CMake configuration file.

plot.py: Python script to generate the visualization plots comparing the MIS found by each algorithm.

Running the C++ Solver

The C++ file requires CMake (version 3.10+) and a C++ compiler supporting C++20.

Configure (Generate Build Files):

`cmake -S . -B build`


Build (Compile the Code):

`cmake --build build`


(This step compiles max_independent_set.cpp and creates the executable MIS_Problem inside the build directory.)

Run:

`./build/MIS_Problem`


Output: A table comparing the size and runtime (ms) of the four algorithms.

Running the Python Plotter

The Python script requires the networkx and matplotlib libraries, and should be run within a virtual environment.

Virtual Environment Setup (If needed):

`python3 -m venv .venv`


`source .venv/bin/activate`


Install Dependencies:

`pip install networkx matplotlib`


Run the Plotting Script:

`python3 plot.py`


Output: A single figure with four subplots, illustrating the specific MIS nodes found by each algorithm on the 4x5 Grid Graph.

![alt text](image.png)