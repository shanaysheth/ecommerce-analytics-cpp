// Singly linked list with a tail pointer: O(1) push_back, O(n) traversal.
#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include <cstddef>
#include <utility>

template <typename T>
class LinkedList {
    struct Node {
        T value;
        Node* next;
    };

public:
    template <typename NodePtr, typename Ref>
    class Iterator {
    public:
        explicit Iterator(NodePtr node) : node_(node) {}
        Ref operator*() const { return node_->value; }
        Iterator& operator++() {
            node_ = node_->next;
            return *this;
        }
        bool operator!=(const Iterator& other) const { return node_ != other.node_; }

    private:
        NodePtr node_;
    };

    LinkedList() = default;
    ~LinkedList() { clear(); }

    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    LinkedList(LinkedList&& other) noexcept { swap(other); }
    LinkedList& operator=(LinkedList&& other) noexcept {
        swap(other);
        return *this;
    }

    T& push_back(T value) {
        Node* node = new Node{std::move(value), nullptr};
        append(node);
        return node->value;
    }

    // Moves the first node to the end of another list without copying the value,
    // so pointers to that value stay valid. Used when the hash table resizes.
    void move_front_to(LinkedList& other) {
        if (!head_) return;
        Node* node = head_;
        head_ = node->next;
        if (!head_) tail_ = nullptr;
        size_--;
        node->next = nullptr;
        other.append(node);
    }

    void clear() {
        while (head_) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }

    T& front() { return head_->value; }
    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    Iterator<Node*, T&> begin() { return Iterator<Node*, T&>(head_); }
    Iterator<Node*, T&> end() { return Iterator<Node*, T&>(nullptr); }
    Iterator<const Node*, const T&> begin() const { return Iterator<const Node*, const T&>(head_); }
    Iterator<const Node*, const T&> end() const { return Iterator<const Node*, const T&>(nullptr); }

private:
    void append(Node* node) {
        if (tail_)
            tail_->next = node;
        else
            head_ = node;
        tail_ = node;
        size_++;
    }

    void swap(LinkedList& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

#endif
