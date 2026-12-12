//============================================================================
// Name        : AVLTree.h
// Author      : Kenneth Greer Jr
// Date        : 11/22/2026
// Version     : 2.0
// Description : Self-balancing AVL tree that replaces the binary search tree
//               from version 1.0. The old tree turned into a linked list when
//               the file was already sorted, so search dropped to O(n) and
//               loading to O(n^2). After every insert this tree rotates any
//               node whose subtrees differ in height by more than 1, so the
//               height stays O(log n) in any input order. Nodes are owned by
//               unique_ptr, so there's no new/delete to get wrong and copying
//               the tree by mistake is a compile error instead of a double free
//============================================================================

#pragma once

#include "Course.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>

/**
 * AVL tree storing Course objects keyed on courseNumber
 * In-order traversal gives courses in alphanumeric order, same as version 1.0
 */
class AVLTree {
private:
    struct Node {
        Course course;
        int height = 1;              // a leaf is height 1, an empty subtree is 0
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        explicit Node(Course c) : course(std::move(c)) {}
    };

    std::unique_ptr<Node> root;
    std::size_t count = 0;

    static int heightOf(const std::unique_ptr<Node>& node) {
        return node ? node->height : 0;
    }

    // positive means left-heavy, negative means right-heavy
    static int balanceOf(const std::unique_ptr<Node>& node) {
        return node ? heightOf(node->left) - heightOf(node->right) : 0;
    }

    static void updateHeight(Node& node) {
        node.height = 1 + std::max(heightOf(node.left), heightOf(node.right));
    }

    // left-heavy fix - the left child moves up and the old root becomes its right child
    static void rotateRight(std::unique_ptr<Node>& node) {
        std::unique_ptr<Node> newRoot = std::move(node->left);
        node->left = std::move(newRoot->right);
        updateHeight(*node);
        newRoot->right = std::move(node);
        updateHeight(*newRoot);
        node = std::move(newRoot);
    }

    // right-heavy fix - mirror of rotateRight
    static void rotateLeft(std::unique_ptr<Node>& node) {
        std::unique_ptr<Node> newRoot = std::move(node->right);
        node->right = std::move(newRoot->left);
        updateHeight(*node);
        newRoot->left = std::move(node);
        updateHeight(*newRoot);
        node = std::move(newRoot);
    }

    // fix the balance at this node on the way back up from an insert
    static void rebalance(std::unique_ptr<Node>& node) {
        updateHeight(*node);
        int balance = balanceOf(node);

        if (balance > 1) {
            // left-right case, straighten out the left child first
            if (balanceOf(node->left) < 0) {
                rotateLeft(node->left);
            }
            rotateRight(node);
        } else if (balance < -1) {
            // right-left case, straighten out the right child first
            if (balanceOf(node->right) > 0) {
                rotateRight(node->right);
            }
            rotateLeft(node);
        }
    }

    // recursion depth is the tree height, which stays under 1.44 log n (about 25 calls for 100,000 courses)
    // the course is passed by reference and only moved once at the leaf, version 1.0 copied it at every level
    static bool insertHelper(std::unique_ptr<Node>& node, Course& course) {
        if (!node) {
            node = std::make_unique<Node>(std::move(course));
            return true;
        }

        int cmp = course.courseNumber.compare(node->course.courseNumber);
        bool inserted;
        if (cmp < 0) {
            inserted = insertHelper(node->left, course);
        } else if (cmp > 0) {
            inserted = insertHelper(node->right, course);
        } else {
            // duplicate course number, the caller decides what to tell the user
            return false;
        }

        // only the nodes on the insert path can be out of balance
        if (inserted) {
            rebalance(node);
        }
        return inserted;
    }

    template <typename Visit>
    static void inOrderHelper(const Node* node, Visit& visit) {
        if (node == nullptr) return;
        inOrderHelper(node->left.get(), visit);
        visit(node->course);
        inOrderHelper(node->right.get(), visit);
    }

    // returns the subtree height, or -1 if the order, a stored height, or the balance is wrong
    static int checkHelper(const Node* node, const std::string* low, const std::string* high) {
        if (node == nullptr) return 0;
        const std::string& key = node->course.courseNumber;
        if ((low && key <= *low) || (high && key >= *high)) return -1;

        int leftHeight = checkHelper(node->left.get(), low, &key);
        int rightHeight = checkHelper(node->right.get(), &key, high);
        if (leftHeight < 0 || rightHeight < 0) return -1;
        if (std::abs(leftHeight - rightHeight) > 1) return -1;
        if (node->height != 1 + std::max(leftHeight, rightHeight)) return -1;
        return node->height;
    }

public:
    /**
     * Inserts a course in O(log n)
     * Returns false and leaves the tree alone if the course number is already in it
     */
    bool insert(Course course) {
        bool inserted = insertHelper(root, course);
        if (inserted) ++count;
        return inserted;
    }

    /**
     * Searches by course number in O(log n), returns nullptr if not found
     * A loop instead of recursion since there's nothing to unwind
     */
    const Course* find(const std::string& courseNumber) const {
        const Node* current = root.get();
        while (current != nullptr) {
            int cmp = courseNumber.compare(current->course.courseNumber);
            if (cmp == 0) return &current->course;
            current = (cmp < 0) ? current->left.get() : current->right.get();
        }
        return nullptr;
    }

    /**
     * Calls visit(course) for every course in alphanumeric order
     * Takes a function instead of printing, so the menu, the benchmark, and the tests can all use it
     */
    template <typename Visit>
    void inOrder(Visit visit) const {
        inOrderHelper(root.get(), visit);
    }

    // used by the tests to prove the tree is still a valid AVL tree
    bool isValid() const {
        return checkHelper(root.get(), nullptr, nullptr) >= 0;
    }

    std::size_t size() const { return count; }
    bool empty() const { return count == 0; }
    int height() const { return heightOf(root); }
};
