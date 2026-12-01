// src/skills/dep_graph.cpp — YOU IMPLEMENT. Spec §6.2.

#include "skills/dep_graph.h"
#include <algorithm>        // for std::find
#include <functional>       // for std::function

bool DepGraph::add_node(const std::string& name) {


    const auto& [it, inserted] = requires_.emplace(name, std::vector<std::string>{});   // Try to insert a new node with an empty requirements list
    if (inserted) {
        required_by_.emplace(name, std::vector<std::string>{});  // Also add an entry in required_by_ for the new node
    }
    return inserted;  // Return true if the node was added, false if it already existed
}




bool DepGraph::add_edge(const std::string& from, const std::string& to) {

    auto it = requires_.find(from);
    if (it == requires_.end()) {
        return false; // 'from' is not a node
    }

    auto& requirements = it->second;
    if (std::find(requirements.begin(), requirements.end(), to) != requirements.end()) {
        return false; // Edge already exists
    }

    requirements.push_back(to);
    required_by_[to].push_back(from);
    return true;
}

bool DepGraph::has_node(const std::string& name) const {

    const auto& it = requires_.find(name);
    return it != requires_.end();
}


std::size_t DepGraph::node_count() const noexcept {
    return requires_.size();
}

const std::vector<std::string>& DepGraph::requirements(const std::string& name) const {

    // Look up the node in the requires_ map and return its requirements if found. Otherwise, return an empty vector
    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator it = requires_.find(name);
    if (it != requires_.end()) {
        return it->second; // Return the requirements vector for the found node
    }

    (void)name;
    static const std::vector<std::string> kNone;
    return kNone;
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    // TODO: DFS with three colors (white / gray = on the current path /
    // black = finished). Spec §6.2 gives the exact error strings, and
    // Appendix D traces the diamond.
    // Clues:
    //  * Keep a vector<string> path of the gray nodes: push_back when a node
    //    turns gray, pop_back when it turns black. When an edge reaches a
    //    gray node x, the cycle is the part of path from x to the end, then
    //    x again. Check yourself with a>b, a>c, c>a: the answer is
    //    "cycle: a -> c -> a" (b is already finished and must not appear).
    //  * Append a node to *out when it turns BLACK (after its requirements),
    //    never when it turns gray.
    //  * Order of checks for each edge: missing node, then gray (cycle),
    //    then white (visit). Black: skip, that is not a cycle.
    //  * Separators are exactly " -> " (space, dash, greater-than, space).

    // Check if the root node exists in the graph
    if (!has_node(root)) {
        *error = "unknown: " + root;
        return false;
    }

    // Initialize all nodes to WHITE (unvisited) before starting DFS
    enum class Color { WHITE, GRAY, BLACK };
    std::unordered_map<std::string, Color> colors;

    for (const auto& kv : requires_) {
        colors[kv.first] = Color::WHITE;
    }

    std::vector<std::string> path; // Track the current DFS path (gray nodes)
    std::function<bool(const std::string&)> dfs = [&](const std::string& node) {

        if (colors[node] == Color::GRAY) {


            // Found a cycle
            auto it = std::find(path.begin(), path.end(), node);
            if (it != path.end()) {
                *error = "cycle: ";

                // Append the cycle path from the first occurrence of the node to the end of the path
                for (; it != path.end(); ++it) {
                    *error += *it;
                    *error += " -> ";
                }
                *error += node;



            }
            return false;
        }

        if (colors[node] == Color::BLACK) {
            return true; // Already processed
        }
        colors[node] = Color::GRAY;
        path.push_back(node);


        // Visit all requirements (edges) of the current node
        for (const auto& req : requirements(node)) {
            if (!has_node(req)) {
                *error = "missing: " + req + " (required by " + node + ")";     // Report missing dependency and which node requires it
                return false;
            }
            if (!dfs(req)) {
                return false;
            }
        }

        // Finished visiting all requirements, mark the node as fully processed
        colors[node] = Color::BLACK;
        path.pop_back();
        out->push_back(node);
        return true;
    };


    out->clear(); // Clear the output vector before starting DFS

    // Start DFS from the root node
    if (!dfs(root)) {
        return false;
    }

    return true; // Successfully processed the root and its dependencies
}

std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    // TODO: BFS over the reversed edges.
    // Clues:
    //  * Mark `name` itself as seen before you start, so a cycle can't add
    //    it to the result.
    //  * The order is by (distance, name). Easiest: sort each BFS level
    //    alphabetically before appending it. Sorting the whole result by
    //    name alone loses the nearest-first order.
    //  * std::queue<std::pair<std::string, int>> (node, distance) works, or
    //    process one level (a vector) at a time.
    (void)name;
    return {};
}
