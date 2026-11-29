// src/memory/memory_index.cpp — YOU IMPLEMENT. Spec §4.3.

#include "memory/memory_index.h"

#include <algorithm>

MemoryIndex::~MemoryIndex() {
    clear();
}

bool MemoryIndex::insert(MemoryRecord rec) {
    Node** current = &root_;    // pointer to the pointer to the current node

    // walk down the tree to find the correct insertion point
    while (*current != nullptr) {
        if (rec.id == (*current)->rec.id) {
            return false; // duplicate id, do not insert
        } else if (rec.id < (*current)->rec.id) {
            current = &((*current)->left);
        } else {
            current = &((*current)->right);
        }
    }

    // insert the new node
    *current = new Node{rec, nullptr, nullptr};
    ++count_;
    return true;
}

const MemoryRecord* MemoryIndex::find(std::uint64_t id) const {
    const Node* current = root_;


    // TODO: walk down from root_ (smaller ids left, larger right). Return the
    // record pointer if found, nullptr if not. The pointer is valid until        // the next insert/remove/clear.
    while (current != nullptr) {
        if (id == current->rec.id) {
            return &(current->rec);
        } else if (id < current->rec.id) {
            current = current->left;
        } else {
            current = current->right;
        }
    }

        return nullptr; // Not found
}

bool MemoryIndex::remove(std::uint64_t id) {
    // TODO: leaf, one child, two children (use the in-order successor or
    // predecessor). Spec Appendix C draws all three.
    // Clue: the successor (leftmost node of the right subtree) has no left
    // child but MAY have a right child: that child takes its place.
    // Clue: --count_ exactly once per successful remove. Counting inside
    // the helper AND here double-counts the two-children case.
    // Clue: when the removed node is the root, root_ itself must change.
    (void)id;
    return false;
}

std::size_t MemoryIndex::size() const noexcept { return count_; }

std::size_t MemoryIndex::height() const {
    std::function<std::size_t(const Node*)> height_of =
        [&](const Node* n) -> std::size_t {
            if (n == nullptr) {
                return 0;
            }
            std::size_t left_height = height_of(n->left);
            std::size_t right_height = height_of(n->right);
            return 1 + std::max(left_height, right_height);
        };

    return height_of(root_);
}

void MemoryIndex::for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const {
    // TODO: left subtree, then fn(node->rec), then right subtree.
    (void)fn;
}

void MemoryIndex::clear() {
    std::function<void(Node*)> destroy = [&](Node* n) {
        if (n) {
            destroy(n->left);
            destroy(n->right);
            delete n;
        }
    };

    destroy(root_);
    root_ = nullptr;
    count_ = 0;
}
