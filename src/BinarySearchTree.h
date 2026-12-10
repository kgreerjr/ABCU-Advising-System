//============================================================================
// Name        : BinarySearchTree.h
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : The unbalanced binary search tree from version 1.0, kept only
//               so the benchmark can compare it against the AVL tree. The
//               insert and search logic is the same as the original, with two
//               changes so it can finish a 100,000 course sorted run without
//               crashing - insert, height, traversal, and cleanup are loops
//               instead of recursion, and the course is moved instead of
//               copied at each level. The program itself never uses this tree
//============================================================================

#pragma once

#include "Course.h"

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * Unbalanced BST keyed on courseNumber, baseline for the benchmark only
 */
class BinarySearchTree {
private:
    struct Node {
        Course course;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        explicit Node(Course c) : course(std::move(c)) {}
    };

    std::unique_ptr<Node> root;
    std::size_t count = 0;

public:
    BinarySearchTree() = default;
    BinarySearchTree(const BinarySearchTree&) = delete;
    BinarySearchTree& operator=(const BinarySearchTree&) = delete;
    ~BinarySearchTree() { clear(); }

    // same rule as version 1.0 - go left if smaller, right if bigger, ignore duplicates
    bool insert(Course course) {
        std::unique_ptr<Node>* link = &root;
        while (*link) {
            int cmp = course.courseNumber.compare((*link)->course.courseNumber);
            if (cmp == 0) return false;
            link = (cmp < 0) ? &(*link)->left : &(*link)->right;
        }
        *link = std::make_unique<Node>(std::move(course));
        ++count;
        return true;
    }

    const Course* find(const std::string& courseNumber) const {
        const Node* current = root.get();
        while (current != nullptr) {
            int cmp = courseNumber.compare(current->course.courseNumber);
            if (cmp == 0) return &current->course;
            current = (cmp < 0) ? current->left.get() : current->right.get();
        }
        return nullptr;
    }

    // in-order traversal with an explicit stack, a sorted load makes this tree 100,000 levels deep
    template <typename Visit>
    void inOrder(Visit visit) const {
        std::vector<const Node*> stack;
        const Node* current = root.get();
        while (current != nullptr || !stack.empty()) {
            while (current != nullptr) {
                stack.push_back(current);
                current = current->left.get();
            }
            current = stack.back();
            stack.pop_back();
            visit(current->course);
            current = current->right.get();
        }
    }

    std::size_t height() const {
        std::size_t tallest = 0;
        std::vector<std::pair<const Node*, std::size_t>> stack;
        if (root) stack.push_back({root.get(), 1});
        while (!stack.empty()) {
            auto [node, depth] = stack.back();
            stack.pop_back();
            if (depth > tallest) tallest = depth;
            if (node->left) stack.push_back({node->left.get(), depth + 1});
            if (node->right) stack.push_back({node->right.get(), depth + 1});
        }
        return tallest;
    }

    // tear the tree down without recursion, the default unique_ptr cleanup would recurse once per level
    void clear() {
        std::vector<std::unique_ptr<Node>> pending;
        if (root) pending.push_back(std::move(root));
        while (!pending.empty()) {
            std::unique_ptr<Node> node = std::move(pending.back());
            pending.pop_back();
            if (node->left) pending.push_back(std::move(node->left));
            if (node->right) pending.push_back(std::move(node->right));
        }
        count = 0;
    }

    std::size_t size() const { return count; }
};
