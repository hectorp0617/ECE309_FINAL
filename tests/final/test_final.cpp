// tests/final/test_final.cpp — YOUR TEST SUITE (spec §8).
//
// You need at least 20 tests. The 8 examples below are given and count:
//   Memory  (4): heap, lru, bst, ctx
//   Policy  (2): pol x2
//   Skills  (2): graph, index
// Write at least 12 more of your own, covering the list in spec §8.
// Name tests <area>_<what> with the areas heap, lru, bst, ctx, pol, graph,
// index, so the summary groups them.
//
//   ./build/test_final              run everything
//   ./build/test_final lru_         only tests whose names start with lru_
//   ./build/test_final =lru_evicts_least_recently_used    one test, exactly
//   ./build/test_final --list       list test names
//
// If a sanitizer error (ASan/UBSan) aborts the run, the tests after it do
// not run: rerun the failing test alone with =its_name and read the FIRST
// stack frame that is in your own file.
//
// CHECK_EQ(a, b) prints both values when it fails (vectors too), so prefer
// it over CHECK(a == b).
//
// Helpers you can use (tests/test_helpers.h): TempDir, write_text,
// write_skill, FixedPolicy, ScriptedConfirmer, LinesInput, StringOutput,
// parse_ok, args1. ManualClock is in policy/policy.h.



//TO DOO
// double check all tests meet the spec requirements
// provide additional tests


#include "../mini_test.h"
#include "../test_helpers.h"

#include "memory/context_builder.h"
#include "memory/memory_index.h"
#include "memory/memory_store.h"
#include "policy/policies.h"
#include "policy/policy_chain.h"
#include "skills/dep_graph.h"
#include "skills/skill_catalog.h"
#include "skills/skill_index.h"
#include "util/lru_cache.h"
#include "util/min_heap.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <algorithm>
#include <random>
#include <chrono>
#include <iostream>

// =========================================================================
// Memory — 4 examples
// =========================================================================

// Example 1 (heap): items come back smallest first, duplicates included.
TEST(heap_pops_in_order) {
    MinHeap<int> h;
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}

// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_evicts_least_recently_used) {
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// Example 3 (bst): removing a node with two children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_two_children) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    CHECK_EQ(t.size(), std::size_t{4});
}

// Example 4 (ctx): the worked example in spec §4.4.
TEST(ctx_spec_example) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

// =========================================================================
// Policy — 2 examples
// =========================================================================

// Example 5 (pol): the sliding window. A request exactly `window` seconds
// after an allowed one no longer counts it.
TEST(pol_rate_limit_window_boundary) {
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

// Example 6 (pol): first Deny wins and later policies are not asked; with no
// Deny, the FIRST Ask is returned unchanged.
TEST(pol_chain_first_deny_stops_first_ask_wins) {
    auto ask1 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask1");
    auto ask2 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask2");
    PolicyChain chain;
    REQUIRE(chain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "ok")));
    REQUIRE(chain.add(std::move(ask1)));
    REQUIRE(chain.add(std::move(ask2)));
    CommandRequest req;
    req.program = "git";
    Decision d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Ask);
    CHECK_EQ(d.policy, std::string("ask1"));

    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no");
    auto after = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "after");
    FixedPolicy* after_ptr = after.get();   // still valid: the chain owns it now
    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(after)));
    d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("no"));
    CHECK_EQ(after_ptr->calls, 0);     // never evaluated: the chain stopped at the Deny
}

// =========================================================================
// Skills — 2 examples
// =========================================================================

// Example 7 (graph): post-order load order, and a cycle message that lists
// only the nodes still on the DFS path (b is already finished).
TEST(graph_order_and_cycle_message) {
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    g.add_edge("a", "b");   // a requires b
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");   // diamond: d is reached twice, but it is not a cycle
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_ranking_and_ties) {
    SkillIndex ix;
    ix.add(0, "format numbers");
    ix.add(1, "csv report with table and numbers");
    ix.add(2, "table format");
    ix.add(3, "unrelated");
    CHECK_EQ(ix.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));
    CHECK_EQ(ix.search("format table", 1), (std::vector<std::size_t>{2}));
    REQUIRE(ix.postings("numbers") != nullptr);
    CHECK_EQ(*ix.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}

// =========================================================================
// Your tests (at least 12 more). Spec §8 lists what they must cover.
// =========================================================================

int main(int argc, char** argv) { return mt::run_all(argc, argv); }

// TEST (1) cases for min_heap and top_k 
TEST(heap_topk) {
    const std::vector<int> items = {5, 1, 4, 1, 3};
    std::vector<int> top3 = top_k(items, 3);
    CHECK_EQ(top3, (std::vector<int>{5, 4, 3}));

    //  Check that requesting the top 0 elements returns an empty vector, as there are no elements to select.
    CHECK(top_k(items, 0).empty());
    CHECK_EQ(top_k(items, items.size() + 1),
         (std::vector<int>{5, 4, 3, 1, 1}));
}

// TEST (1.1) cases for min_heap when empty
TEST(heap_topk_empty) {
    MinHeap<int> heap;

    bool top_empty = false;

    //attempt to get the top element from an empty heap should throw an exception
    try {
        heap.top();
    } catch (const std::out_of_range&) {
        top_empty = true;
    }
    CHECK(top_empty);

    bool pop_empty = false;


    //attempt to pop the top element from an empty heap should throw an exception
    try {
        heap.pop();
    } catch (const std::out_of_range&) {
        pop_empty = true;
    }
    CHECK(pop_empty);
}


// TEST (2) cases for lru_cache with capacity 0 and 1
TEST(lru_zero_capacity) {
    LruCache<std::string, int> c(0);
    c.put("a", 1);
    CHECK(!c.contains("a"));
    CHECK_EQ(c.stats().evictions, std::size_t{0});
}


// TEST (3) cases for lru_cache with capacity 1
TEST(lru_capacity_one) {
    LruCache<std::string, int> c(1);
    c.put("a", 1);
    CHECK(c.contains("a"));

    // Update the value for the existing key "a"
    c.put("a", 10);
    CHECK_EQ(c.size(), std::size_t{1});
    CHECK_EQ(c.stats().evictions, std::size_t{0});
    CHECK_EQ(c.stats().hits, std::size_t{0});
    CHECK_EQ(c.stats().misses, std::size_t{0});

    // Retrieve the value for key "a"
    const auto* value = c.get("a");
    REQUIRE(value != nullptr);
    CHECK_EQ(*value, 10);
    CHECK_EQ(c.stats().hits, std::size_t{1});


    // Attempt to get a missing key
    CHECK(c.get("missing") == nullptr);
    CHECK_EQ(c.stats().misses, std::size_t{1});


    // Insert a new key "b" which should evict "a" due to capacity 1
    c.put("b", 2);
    CHECK(!c.contains("a"));
    CHECK(c.contains("b"));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// TEST (4) cases for lru_cache with multiple puts and gets
TEST(lru_erase_node) {
    LruCache<std::string, int> c(4);

    // Fill the cache with 4 items
    c.put("a", 1);
    c.put("b", 2);
    c.put("c", 3);
    c.put("d", 4);

    REQUIRE(c.erase("c"));  // Middle
    CHECK(!c.contains("c"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"d", "b", "a"}));

    REQUIRE(c.erase("d"));  // Head
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"b", "a"}));

    REQUIRE(c.erase("a"));  // Tail
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"b"}));

    REQUIRE(c.erase("b"));  // Last node
    CHECK(c.keys_mru_to_lru().empty());
    CHECK_EQ(c.size(), std::size_t{0});

    CHECK(!c.erase("b"));  // Missing key
    CHECK_EQ(c.stats().evictions, std::size_t{0});
}

// TEST (5) cases for lru_cache clear method
TEST(bst_clear) {
    MemoryIndex t;

    // Insert some records
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    t.clear();
    CHECK_EQ(t.size(), std::size_t{0});
    CHECK(t.find(50) == nullptr);

    // Test inserting after clear
    REQUIRE(t.insert(MemoryRecord{50, "m50"}));
    CHECK_EQ(t.size(), std::size_t{1});
    CHECK(t.find(50) != nullptr);
}

// TEST (6) cases for bst remove method with one child
TEST(bst_remove_one_child) {
    MemoryIndex t;

    // Fill the tree with nodes, including a node with one child (70 has child 60)
    for (std::uint64_t id : {50, 30, 70, 60}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));  // Node with one child (60)
    std::vector<std::uint64_t> ids;

    // Traverse the tree in-order to verify the structure after removal
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });       // Collect IDs in ascending order
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60}));
    CHECK(t.find(70) == nullptr);
    CHECK_EQ(t.size(), std::size_t{3});

    CHECK(!t.insert(MemoryRecord{50, "replacement"}));  // Duplicate key should not be inserted
    CHECK_EQ(t.size(), std::size_t{3});  // Size should remain unchanged after attempting to insert duplicate key

    const MemoryRecord* rec = t.find(50);
    REQUIRE(rec != nullptr);
    CHECK_EQ(rec->text, std::string("m50"));
    
    // Remove the node with one child (60) and verify the tree structure and size afterwards
    REQUIRE(t.remove(60));  // Remove the remaining child of the previously removed node (70)
    CHECK(t.find(60) == nullptr);
    CHECK_EQ(t.size(), std::size_t{2});

    REQUIRE(t.remove(50));  // Remove the root node
    CHECK(t.find(50) == nullptr);
    CHECK_EQ(t.size(), std::size_t{1});
    CHECK(t.find(30) != nullptr); // Node 30 should still exist
}

// TEST (7)  
TEST(bst_height) {
    MemoryIndex t;
    CHECK_EQ(t.height(), std::size_t{0});  // Empty tree
    REQUIRE(t.insert(MemoryRecord{50, "m50"}));
    CHECK_EQ(t.height(), std::size_t{1});  // Single node
    REQUIRE(t.insert(MemoryRecord{30, "m30"}));
    REQUIRE(t.insert(MemoryRecord{70, "m70"}));
    CHECK_EQ(t.height(), std::size_t{2});  // Two levels
    REQUIRE(t.insert(MemoryRecord{60, "m60"}));
    CHECK_EQ(t.height(), std::size_t{3});  // Three levels
}

// TEST (8) cases for bst find method
TEST(bst_find) {
    MemoryIndex t;
    REQUIRE(t.insert(MemoryRecord{50, "m50"}));
    REQUIRE(t.insert(MemoryRecord{30, "m30"}));
    REQUIRE(t.insert(MemoryRecord{70, "m70"}));
    const MemoryRecord* rec = t.find(30);
    REQUIRE(rec != nullptr);
    CHECK_EQ(rec->text, std::string("m30"));
    CHECK(t.find(100) == nullptr);  // Not found
}

// TEST (9) collect visited ID
TEST(bst_for_each_in_order) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    std::vector<std::uint64_t> visited_ids;

    // Use for_each_in_order to collect IDs in ascending order
    t.for_each_in_order([&visited_ids](const MemoryRecord& record) {
        visited_ids.push_back(record.id);
    });
    CHECK_EQ(visited_ids, (std::vector<std::uint64_t>{30, 50, 60, 70, 80}));
}

//TEST (10) dependents 
TEST(graph_dependents) {
    DepGraph g;

    // Setup a dependency graph with nodes a, b, c, z and edges a->b, z->c, b->c
    REQUIRE(g.add_node("a"));
    REQUIRE(g.add_node("b"));
    REQUIRE(g.add_node("c"));
    REQUIRE(g.add_node("z"));

    // Add edges to the dependency graph
    REQUIRE(g.add_edge("a", "b"));
    REQUIRE(g.add_edge("z", "c"));
    REQUIRE(g.add_edge("b", "c"));


    // Test dependents of nodes "b", "c", and "a"
    CHECK_EQ(g.dependents("b"), (std::vector<std::string>{"a"}));
    CHECK_EQ(g.dependents("c"), (std::vector<std::string>{"b", "z", "a"}));
    CHECK(g.dependents("a").empty());
}


//TEST (11) search in SkillIndex
TEST(index_search) {
    SkillIndex index;

    // Add documents with fruit keywords
    index.add(1, "apple orange banana");
    index.add(2, "orange banana");
    index.add(3, "apple banana");

    // Search for "apple" should return documents 1 and 3
    auto result = index.search("apple", 10);
    CHECK_EQ(result, (std::vector<std::size_t>{1, 3}));

    // Search for "orange" should return documents 1 and 2
    result = index.search("orange", 10);
    CHECK_EQ(result, (std::vector<std::size_t>{1, 2}));

    // Search for "banana" should return documents 1, 2, and 3
    result = index.search("banana", 10);
    CHECK_EQ(result, (std::vector<std::size_t>{1, 2, 3}));

    // Search for "grape" should return an empty vector
    result = index.search("grape", 10);
    CHECK(result.empty());
}

//TEST (12!!!!!!!!!!!!) word count in SkillIndex
TEST(index_word_count) {
    SkillIndex index;

    // Initially, the index should have zero unique words
    CHECK_EQ(index.word_count(), std::size_t{0});

    // Add documents with fruit keywords
    index.add(1, "apple apple orange banana");
    index.add(2, "orange banana");
    index.add(3, "apple banana");

    // The index should now have 3 unique words: apple, orange, banana
    CHECK_EQ(index.word_count(), std::size_t{3});


    // Check the postings list for the word "apple"
    const auto* apple = index.postings("apple");
    REQUIRE(apple != nullptr);
    CHECK_EQ(*apple, (std::vector<std::size_t>{1, 3}));
}

//TEST (13) context selection with protected items and token limit
TEST(ctx_protected) {

    // Define a set of context items with roles, token counts, and protection flags
    const std::vector<ContextItem> context_items = {
        {Role::System, 10, false}, {Role::Tool, 10, true}, {Role::Assistant, 10, false}
    };

    const ContextPlan plan = select_context(context_items, 15, 0);      // Select context with a limit of 15 and starting index 0

    // Check the selected context plan
    CHECK_EQ(plan.keep, (std::vector<std::size_t>{0, 1}));
    CHECK_EQ(plan.total_tokens, std::size_t{20});
    CHECK(plan.over_budget);
}

//TEST (14) individual decisions and nested policy chain
TEST(pol_individual_decisions_and_nested_chain) {
    using Kind = Decision::Kind;

    // Define some command requests to be evaluated against different policies
    // Each command request consists of a command, its arguments, and an optional working directory
    const CommandRequest git{"git", {"status"}, ""};
    const CommandRequest echo{"echo", {"hello"}, ""};
    const CommandRequest blocked{"echo", {"blocked"}, ""};

    // Define the expected decisions for each command request under the allowlist policy
    AllowlistPolicy allowlist({"git"});
    CHECK(allowlist.evaluate(git).kind == Kind::Allow);
    const Decision expected_denial = allowlist.evaluate(echo);
    CHECK(expected_denial.kind == Kind::Deny);

    ArgumentPatternPolicy patterns({"", "blocked"});        // Define an argument pattern policy that allows any command except those with the argument "blocked"
    CHECK(patterns.evaluate(echo).kind == Kind::Allow);
    CHECK(patterns.evaluate(blocked).kind == Kind::Deny);

    // Define a confirmation policy that asks for confirmation on certain commands
    // In this case, it will ask for confirmation on the "git" command
    ConfirmPolicy confirm({"git"});
    CHECK(confirm.evaluate(git).kind == Kind::Ask);
    CHECK(confirm.evaluate(echo).kind == Kind::Allow);

    // Define a nested policy chain where the inner chain contains an allowlist policy and the outer chain wraps the inner chain
    // This allows us to test how decisions propagate through nested chains and ensure that the outer chain correctly enforces the inner chain's rules
    auto inner = std::make_unique<PolicyChain>();
    REQUIRE(inner->add(std::make_unique<AllowlistPolicy>(
        std::vector<std::string>{"git"})));

    PolicyChain outer;
    REQUIRE(outer.add(std::move(inner)));

    // Evaluate the outer policy chain with a command that is not allowed by the inner allowlist policy
    // The expected result is that the outer chain will deny the command, reflecting the inner chain's decision
    const Decision actual_denial = outer.evaluate(echo);
    CHECK(actual_denial.kind == Kind::Deny);
    CHECK_EQ(actual_denial.policy, expected_denial.policy);
    CHECK_EQ(actual_denial.reason, expected_denial.reason);
}

// Test the behavior of the dependency graph when encountering chains, cycles, and missing nodes
TEST(graph_chain_and_dfs_errors) {
    DepGraph chain;


    // Add nodes and edges to form a simple chain: a -> b -> c
    REQUIRE(chain.add_node("a"));
    REQUIRE(chain.add_node("b"));
    REQUIRE(chain.add_node("c"));
    REQUIRE(chain.add_edge("a", "b"));
    REQUIRE(chain.add_edge("b", "c"));

    std::vector<std::string> order;     // This will hold the topological order of nodes starting from "a" if no cycles or missing nodes are encountered
    std::string error;// This will hold any error message encountered during the topological ordering, such as cycles or missing nodes

    REQUIRE(chain.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"c", "b", "a"}));

    REQUIRE(chain.add_edge("c", "a"));
    CHECK(!chain.order_from("a", &order, &error));
    CHECK_EQ(error, std::string{"cycle: a -> b -> c -> a"});


    // Test a self-loop scenario where a node depends on itself, which should be detected as a cycle
    DepGraph self_loop;
    REQUIRE(self_loop.add_node("a"));
    REQUIRE(self_loop.add_edge("a", "a"));
    CHECK(!self_loop.order_from("a", &order, &error));
    CHECK_EQ(error, std::string{"cycle: a -> a"});


    // Test a scenario where a required node is missing from the graph, which should be reported as an error
    DepGraph missing;
    REQUIRE(missing.add_node("a"));
    REQUIRE(missing.add_node("b"));
    REQUIRE(missing.add_edge("a", "b"));
    REQUIRE(missing.add_edge("b", "gone"));
    CHECK(!missing.order_from("a", &order, &error));
    CHECK_EQ(error, std::string{"missing: gone (required by b)"});
}

// Test the performance comparison between the top_k function and a full sort operation on a large random dataset
TEST(heap_topk_vs_sort) {


    // Measure the performance of top_k versus full sort using a large random dataset
    using Clock = std::chrono::steady_clock;
    using Microseconds = std::chrono::duration<double, std::micro>;

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> distribution(0, 1000000);
    std::vector<int> items(100000);

    // Fill the items vector with random values from the distribution
    for (int& value : items) {
        value = distribution(rng);
    }

    auto sorted = items;
    constexpr std::size_t k = 10;

    const auto heap_start = Clock::now();
    const auto best = top_k(items, k);
    const auto heap_end = Clock::now();

    const auto sort_start = Clock::now();
    // Sort the entire copy in descending order using std::sort
    std::sort(sorted.begin(), sorted.end(), std::greater<int>());
    const auto sort_end = Clock::now();

    sorted.resize(k);
    CHECK_EQ(best, sorted);

    // Print the measured execution times for top_k and full sort in microseconds
    std::cout << "top_k: " << Microseconds(heap_end - heap_start).count()
              << " us\n";
    std::cout << "full sort: " << Microseconds(sort_end - sort_start).count()
              << " us\n";
}

//Test ordered versus unordered insertion in a binary search tree to observe the impact on tree height
TEST(bst_height_test) {


    std::vector<std::uint64_t> ids;

    // Generate a sequence of IDs from 1 to 1000 to test ordered versus shuffled insertion into the BST
    for (std::uint64_t id = 1; id <= 1000; ++id) {
        ids.push_back(id);
    }

    MemoryIndex ordered;

    // Insert the IDs into the ordered MemoryIndex in ascending order to simulate ordered insertion into the BST
    for (const auto id : ids) {
        REQUIRE(ordered.insert(MemoryRecord{id, ""}));
    }

    std::mt19937 rng(42);       // Initialize the random number generator with a fixed seed for reproducibility
    std::shuffle(ids.begin(), ids.end(), rng);// Shuffle the IDs to simulate unordered insertion into the BST


    // Insert the shuffled IDs into a new MemoryIndex to simulate unordered insertion into the BST
    MemoryIndex shuffled;
    for (const auto id : ids) {
        REQUIRE(shuffled.insert(MemoryRecord{id, ""}));
    }




    // Print the heights of the ordered and shuffled BSTs to observe the difference in tree balance due to insertion order
    std::cout << "Ordered BST height: " << ordered.height() << '\n';
    std::cout << "Shuffled BST height: " << shuffled.height() << '\n';


    // Check that the ordered BST has the maximum possible height and the shuffled BST is shorter due to better balance.
    CHECK_EQ(ordered.height(), std::size_t{1000});
    CHECK(shuffled.height() < ordered.height());
}

// Benchmark the performance of indexed search versus linear search for different numbers of documents
TEST(index_search_vs_linear) {
    using Clock = std::chrono::steady_clock;
    using Microseconds = std::chrono::duration<double, std::micro>;

    constexpr std::size_t k = 10;
    constexpr int repeats = 100;
    const std::string query = "apple banana";

    for (std::size_t n : {100, 1000, 5000}) {
        std::vector<std::string> docs;
        SkillIndex index;

        for (std::size_t id = 0; id < n; ++id) {
            // append a document to docs, then index docs.back() under id
                
            if (id % 10 == 0) {
                docs.push_back("apple banana");
            } else if (id % 10 == 1) {
                docs.push_back("apple orange");
            } else {
                docs.push_back("grape pear");
            }
            index.add(id, docs.back());     // Add the document to the index under the given id
        }

        std::vector<std::size_t> indexed;
        const auto indexed_start = Clock::now();        // Record the start time for the indexed search benchmark
        for (int run = 0; run < repeats; ++run) {
            // Assign index.search(query, k) to indexed.
            indexed = index.search(query, k);
        }
        const auto indexed_end = Clock::now();          // Record the end time for the indexed search benchmark

        std::vector<std::size_t> linear;
        const auto linear_start = Clock::now();         // Record the start time for the linear search benchmark

        // Perform the linear search benchmark for the specified number of repeats.
        for (int run = 0; run < repeats; ++run) {
            
            // Assign linear_search(docs, query, k) to linear.
            linear = linear_search(docs, query, k);
        }
        const auto linear_end = Clock::now();           // Record the end time for the linear search benchmark

        CHECK_EQ(indexed, linear);

        // convert each elapsed time to microseconds and divide by repeats
        const double indexed_avg = std::chrono::duration_cast<Microseconds>(indexed_end - indexed_start).count() / repeats;
        const double linear_avg = std::chrono::duration_cast<Microseconds>(linear_end - linear_start).count() / repeats;



        // print n and both averages
        std::cout << "n = " << n << ", indexed: " << indexed_avg << " us/query, linear: " << linear_avg << " us/query\n";
    }
}





