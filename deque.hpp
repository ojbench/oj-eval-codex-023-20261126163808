#ifndef SJTU_DEQUE_HPP
#define SJTU_DEQUE_HPP
#include "exceptions.hpp"
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace sjtu {
template<class T> class deque {
    struct block {
        block *prev = nullptr, *next = nullptr;
        std::size_t start = 0, count = 0, capacity;
        T **data;
        explicit block(std::size_t cap) : capacity(cap), data(new T *[cap]) {}
        ~block() { delete[] data; }
        T *&at(std::size_t i) { return data[(start + i) % capacity]; }
        void append(T *p) { at(count++) = p; }
        void prepend(T *p) {
            start = (start + capacity - 1) % capacity;
            data[start] = p;
            ++count;
        }
        T *remove_back() { return at(--count); }
        T *remove_front() {
            T *p = at(0);
            start = (start + 1) % capacity;
            --count;
            return p;
        }
    };
    block *first_ = nullptr, *last_ = nullptr;
    std::size_t size_ = 0, width_ = 32;

    void link_after(block *a, block *b) {
        b->prev = a;
        b->next = a ? a->next : first_;
        if (b->next) b->next->prev = b;
        else last_ = b;
        if (a) a->next = b;
        else first_ = b;
    }
    void unlink(block *b) {
        if (b->prev) b->prev->next = b->next;
        else first_ = b->next;
        if (b->next) b->next->prev = b->prev;
        else last_ = b->prev;
        delete b;
    }
    // Rebuild only across widely separated size thresholds. Elements stay put.
    void rebuild(std::size_t width) {
        block *head = nullptr, *tail = nullptr;
        try {
            for (block *b = first_; b; b = b->next) {
                for (std::size_t i = 0; i < b->count; ++i) {
                    if (!tail || tail->count == width) {
                        block *fresh = new block(2 * width);
                        fresh->prev = tail;
                        if (tail) tail->next = fresh;
                        else head = fresh;
                        tail = fresh;
                    }
                    tail->append(b->at(i));
                }
            }
        } catch (...) {
            while (head) { block *next = head->next; delete head; head = next; }
            throw;
        }
        while (first_) unlink(first_);
        first_ = head;
        last_ = tail;
        width_ = width;
    }
    void adjust_width() {
        if (size_ > width_ * width_) rebuild(width_ * 2);
        else if (width_ > 32 && size_ < width_ * width_ / 16)
            rebuild(width_ / 2);
    }
    block *locate(std::size_t &index) const {
        if (index < size_ / 2) {
            block *b = first_;
            while (index >= b->count) { index -= b->count; b = b->next; }
            return b;
        }
        std::size_t reverse = size_ - 1 - index;
        block *b = last_;
        while (reverse >= b->count) { reverse -= b->count; b = b->prev; }
        index = b->count - 1 - reverse;
        return b;
    }
    void rebalance(block *b) {
        if (!b->count) { unlink(b); return; }
        if (b->count >= width_ / 2 || !b->prev || !b->next) return;
        block *right = b->next;
        if (b->count + right->count <= 2 * width_) {
            while (right->count) b->append(right->remove_front());
            unlink(right);
        } else {
            std::size_t target = (b->count + right->count) / 2;
            while (b->count < target) b->append(right->remove_front());
        }
    }
    void swap(deque &other) noexcept {
        std::swap(first_, other.first_);
        std::swap(last_, other.last_);
        std::swap(size_, other.size_);
        std::swap(width_, other.width_);
    }

public:
    template<bool Constant> class basic_iterator {
        friend class deque;
        template<bool> friend class basic_iterator;
        const deque *owner_ = nullptr;
        block *block_ = nullptr;
        std::size_t offset_ = 0;
        basic_iterator(const deque *owner, block *b, std::size_t offset)
            : owner_(owner), block_(b), offset_(offset) {}
        std::size_t position() const {
            if (!owner_) throw invalid_iterator();
            std::size_t result = 0;
            for (block *b = owner_->first_; b; b = b->next) {
                if (b == block_) {
                    if (offset_ >= b->count) throw invalid_iterator();
                    return result + offset_;
                }
                result += b->count;
            }
            if (!block_ && offset_ == 0) return result;
            throw invalid_iterator();
        }
        void advance(std::ptrdiff_t n) {
            if (!owner_) throw invalid_iterator();
            if (n >= 0) {
                while (block_ && static_cast<std::size_t>(n) >= block_->count - offset_) {
                    n -= block_->count - offset_;
                    block_ = block_->next;
                    offset_ = 0;
                }
                if (!block_ && n) throw invalid_iterator();
                offset_ += n;
            } else {
                std::size_t remaining = static_cast<std::size_t>(-n);
                if (!block_) { block_ = owner_->last_; offset_ = block_ ? block_->count : 0; }
                while (remaining > offset_) {
                    remaining -= offset_;
                    block_ = block_ ? block_->prev : nullptr;
                    if (!block_) throw invalid_iterator();
                    offset_ = block_->count;
                }
                offset_ -= remaining;
            }
        }
    public:
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = typename std::conditional<Constant, const T &, T &>::type;
        using pointer = typename std::conditional<Constant, const T *, T *>::type;
        basic_iterator() = default;
        template<bool C, typename std::enable_if<Constant && !C, int>::type = 0>
        basic_iterator(const basic_iterator<C> &other)
            : owner_(other.owner_), block_(other.block_), offset_(other.offset_) {}
        basic_iterator operator+(const int &n) const { auto r = *this; r.advance(n); return r; }
        basic_iterator operator-(const int &n) const { auto r = *this; r.advance(-static_cast<std::ptrdiff_t>(n)); return r; }
        basic_iterator &operator+=(const int &n) { advance(n); return *this; }
        basic_iterator &operator-=(const int &n) { advance(-static_cast<std::ptrdiff_t>(n)); return *this; }
        template<bool C> int operator-(const basic_iterator<C> &rhs) const {
            if (!owner_ || owner_ != rhs.owner_) throw invalid_iterator();
            return static_cast<int>(static_cast<std::ptrdiff_t>(position()) - static_cast<std::ptrdiff_t>(rhs.position()));
        }
        basic_iterator &operator++() { advance(1); return *this; }
        basic_iterator operator++(int) { auto old = *this; ++*this; return old; }
        basic_iterator &operator--() { advance(-1); return *this; }
        basic_iterator operator--(int) { auto old = *this; --*this; return old; }
        reference operator*() const {
            if (!owner_ || !block_ || offset_ >= block_->count) throw invalid_iterator();
            return *block_->at(offset_);
        }
        pointer operator->() const noexcept { return block_->at(offset_); }
        template<bool C> bool operator==(const basic_iterator<C> &rhs) const {
            return owner_ == rhs.owner_ && block_ == rhs.block_ && offset_ == rhs.offset_;
        }
        template<bool C> bool operator!=(const basic_iterator<C> &rhs) const { return !(*this == rhs); }
    };
    using iterator = basic_iterator<false>;
    using const_iterator = basic_iterator<true>;

    deque() = default;
    deque(const deque &other) {
        width_ = other.width_;
        try {
            for (block *b = other.first_; b; b = b->next)
                for (std::size_t i = 0; i < b->count; ++i) push_back(*b->at(i));
        } catch (...) { clear(); throw; }
    }
    ~deque() { clear(); }
    deque &operator=(const deque &other) {
        if (this != &other) { deque copy(other); swap(copy); }
        return *this;
    }
    T &at(const std::size_t &pos) {
        if (pos >= size_) throw index_out_of_bound();
        std::size_t i = pos;
        block *b = locate(i);
        return *b->at(i);
    }
    const T &at(const std::size_t &pos) const {
        if (pos >= size_) throw index_out_of_bound();
        std::size_t i = pos;
        block *b = locate(i);
        return *b->at(i);
    }
    T &operator[](const std::size_t &pos) { return at(pos); }
    const T &operator[](const std::size_t &pos) const { return at(pos); }
    const T &front() const { if (empty()) throw container_is_empty(); return *first_->at(0); }
    const T &back() const { if (empty()) throw container_is_empty(); return *last_->at(last_->count - 1); }
    iterator begin() { return iterator(this, first_, 0); }
    iterator end() { return iterator(this, nullptr, 0); }
    const_iterator begin() const { return cbegin(); }
    const_iterator end() const { return cend(); }
    const_iterator cbegin() const { return const_iterator(this, first_, 0); }
    const_iterator cend() const { return const_iterator(this, nullptr, 0); }
    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    void clear() {
        while (first_) {
            while (first_->count) delete first_->remove_back();
            unlink(first_);
        }
        size_ = 0;
        width_ = 32;
    }
    void push_back(const T &value) {
        std::unique_ptr<T> p(new T(value));
        if (!last_ || last_->count == last_->capacity) link_after(last_, new block(2 * width_));
        last_->append(p.release());
        ++size_;
        adjust_width();
    }
    void push_front(const T &value) {
        std::unique_ptr<T> p(new T(value));
        if (!first_ || first_->count == first_->capacity) link_after(nullptr, new block(2 * width_));
        first_->prepend(p.release());
        ++size_;
        adjust_width();
    }
    void pop_back() {
        if (empty()) throw container_is_empty();
        delete last_->remove_back();
        --size_;
        if (!last_->count) unlink(last_);
        adjust_width();
    }
    void pop_front() {
        if (empty()) throw container_is_empty();
        delete first_->remove_front();
        --size_;
        if (!first_->count) unlink(first_);
        adjust_width();
    }
    iterator insert(iterator pos, const T &value) {
        if (pos.owner_ != this) throw invalid_iterator();
        std::size_t index = pos.position();
        if (index == size_) { push_back(value); return end() - 1; }
        if (index == 0) { push_front(value); return begin(); }
        std::unique_ptr<T> p(new T(value));
        block *b = pos.block_;
        std::size_t offset = pos.offset_;
        if (b->count == b->capacity) {
            block *right = new block(2 * width_);
            for (std::size_t i = width_; i < b->count; ++i) right->append(b->at(i));
            b->count = width_;
            link_after(b, right);
            if (offset >= width_) { offset -= width_; b = right; }
        }
        for (std::size_t i = b->count; i > offset; --i) b->at(i) = b->at(i - 1);
        b->at(offset) = p.release();
        ++b->count;
        ++size_;
        adjust_width();
        return begin() + static_cast<int>(index);
    }
    iterator erase(iterator pos) {
        if (empty()) throw container_is_empty();
        if (pos.owner_ != this) throw invalid_iterator();
        std::size_t index = pos.position();
        if (index == size_) throw invalid_iterator();
        if (index == 0) { pop_front(); return begin(); }
        if (index + 1 == size_) { pop_back(); return end(); }
        block *b = pos.block_;
        delete b->at(pos.offset_);
        for (std::size_t i = pos.offset_; i + 1 < b->count; ++i) b->at(i) = b->at(i + 1);
        --b->count;
        --size_;
        rebalance(b);
        adjust_width();
        return begin() + static_cast<int>(index);
    }
};
}
#endif
