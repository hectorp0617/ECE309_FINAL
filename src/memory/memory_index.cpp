// src/memory/memory_index.cpp — YOU IMPLEMENT. Spec §4.3.

#include "memory/memory_index.h"

MemoryIndex::~MemoryIndex() {

    // destruct all nodes in the tree to free memory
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
    Node** current = &root_; // pointer to the pointer to the current node

    // walk down the tree to find the node to remove
    while (*current != nullptr) {
        if (id == (*current)->rec.id) {
            break;
        } else if (id < (*current)->rec.id) {
            current = &((*current)->left);
        } else {
            current = &((*current)->right);
        }
    }

    if (*current == nullptr) {
        return false; // id not found
    }

    // found the node to remove
    Node* node_to_remove = *current;

    // case 1: node has no children
    if (node_to_remove->left == nullptr && node_to_remove->right == nullptr) {
        if (*current == node_to_remove) {
            *current = nullptr;
        } else {
            root_ = nullptr;
        }
        delete node_to_remove;
        --count_;
        return true;
    }

    // case 2: node has one child
    if (node_to_remove->left == nullptr || node_to_remove->right == nullptr) {
        Node* child = node_to_remove->left ? node_to_remove->left : node_to_remove->right;
        if (*current == node_to_remove) {
            *current = child;
        } else {
            root_ = child;
        }
        delete node_to_remove;
        --count_;
        return true;
    }

    // case 3: node has two children
    // find the in-order successor (leftmost node of the right subtree)
    Node** successor_parent = &node_to_remove->right;
    Node* successor = *successor_parent;
    while (successor->left != nullptr) {
        successor_parent = &successor->left;
        successor = *successor_parent;
    }

    // replace the data of the node to remove with the data of the successor
    node_to_remove->rec = successor->rec;

    // remove the successor
    *successor_parent = successor->right;
    delete successor;
    --count_;
    return true;
}

std::size_t MemoryIndex::size() const noexcept { return count_; }

std::size_t MemoryIndex::height() const {
    // TODO: empty tree = 0, one node = 1, otherwise 1 + the taller child.

    // Use a recursive lambda to compute the height of a subtree.
    std::function<std::size_t(const Node*)> height_of = [&](const Node* n) -> std::size_t {
        // Base case: if the node is null, the height is 0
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


    // use a recursive lambda to perform in-order traversal of the tree
    const std::function<void(const Node*)> in_order = [&](const Node* n) {
        if (n != nullptr) {
            in_order(n->left); // visit left subtree
            fn(n->rec); // visit current node
            in_order(n->right); // visit right subtree
        }
    };
    in_order(root_);
}

void MemoryIndex::clear() {

    // Delete every node, reset root_ and count_ to 0  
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
