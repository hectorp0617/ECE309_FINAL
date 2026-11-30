// src/memory/context_builder.cpp — YOU IMPLEMENT. Spec §4.4.

#include "memory/context_builder.h"
#include "util/min_heap.h"

ContextPlan select_context(const std::vector<ContextItem>& items,
                           std::size_t budget, std::size_t keep_recent) {
    // TODO: total the tokens; if they fit, keep everything. Otherwise push
    // every unprotected item onto a MinHeap keyed on (drop_rank(role), index)
    // and pop/drop until the total fits or the heap is empty.
    //
    // Clues:
    //  * Heap entries:  MinHeap<std::pair<int, std::size_t>> heap;
    //    std::pair compares .first, then .second, which is exactly
    //    "lowest rank first, then oldest first".
    //  * "The last keep_recent items" start at index items.size() - keep_recent,
    //    but these are unsigned: if keep_recent > items.size() that
    //    subtraction wraps around to a huge number. Handle that case first.
    //  * A vector<bool> keep(items.size(), true) makes the final pass easy:
    //    collect the indices still marked true, in ascending order.
    //  * total_tokens is the sum of the KEPT items; over_budget is
    //    total_tokens > budget.

    

    ContextPlan plan;
    
    std::vector<bool> keep(items.size(), true); // Initialize all items to be kept

    //sum the tokens of all items
    std::size_t total_tokens = 0;
    for (const auto& item : items) {
        total_tokens += item.tokens;
    }

    //find first index of the last keep_recent items
    std::size_t start_index = (keep_recent > items.size()) ? 0 : items.size() - keep_recent;

    //push unprotected items onto the heap
    MinHeap<std::pair<int, std::size_t>> heap;
    for (std::size_t i = 0; i < items.size(); ++i) {

        // If the item is not pinned and is before the start_index, push it onto the heap
        if (!items[i].pinned && i < start_index) {
            heap.push({static_cast<int>(items[i].role), i});
        }
    }

    //pop/drop items from the heap until the total fits or the heap is empty
    while (total_tokens > budget && !heap.empty()) {
        auto [role, index] = heap.pop();
        keep[index] = false; // Mark the item to be dropped
        total_tokens -= items[index].tokens; // Subtract the tokens of the dropped item
    }

    //append indiices of kept items to the plan.keep vector
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (keep[i]) {
            plan.keep.push_back(i);
        }
    }   

    //set the total_tokens and over_budget fields of the plan
    plan.total_tokens = total_tokens;
    plan.over_budget = (total_tokens > budget);


    (void)items;
    (void)budget;
    (void)keep_recent;
    return {};
}
