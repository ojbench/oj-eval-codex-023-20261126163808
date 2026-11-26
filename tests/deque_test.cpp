#include "deque.hpp"
#include <cassert>
#include <deque>
#include <iostream>
#include <random>
#include <stdexcept>

struct Value {
    static int alive;
    static int budget;
    int value;
    Value() = delete;
    explicit Value(int v) : value(v) { ++alive; }
    Value(const Value &v) : value(v.value) {
        if (budget == 0) throw std::runtime_error("copy");
        if (budget > 0) --budget;
        ++alive;
    }
    Value &operator=(const Value &) = delete;
    ~Value() { --alive; }
};
int Value::alive = 0;
int Value::budget = -1;

template<class Exception, class F> void throws(F f) {
    bool caught = false;
    try { f(); } catch (const Exception &) { caught = true; }
    assert(caught);
}

void compare(const sjtu::deque<int> &a, const std::deque<int> &b) {
    assert(a.size() == b.size());
    auto it = a.cbegin();
    for (std::size_t i = 0; i < b.size(); ++i, ++it) {
        assert(*it == b[i]);
        assert(a[i] == b[i]);
    }
    assert(it == a.cend());
    for (std::size_t i = b.size(); i > 0;) { --it; assert(*it == b[--i]); }
    assert(it == a.cbegin());
    assert(a.cend() - a.cbegin() == static_cast<int>(b.size()));
}

int main() {
    sjtu::deque<int> a, other;
    std::deque<int> b;
    throws<sjtu::container_is_empty>([&] { a.pop_front(); });
    throws<sjtu::container_is_empty>([&] { a.pop_back(); });
    throws<sjtu::container_is_empty>([&] { a.front(); });
    throws<sjtu::index_out_of_bound>([&] { a.at(0); });
    throws<sjtu::invalid_iterator>([&] { a.insert(other.begin(), 1); });
    throws<sjtu::invalid_iterator>([&] { (void)(a.begin() - other.end()); });
    std::mt19937 rng(2642);
    for (int round = 0; round < 4; ++round) {
        for (int i = 0; i < 20000; ++i) {
            int v = static_cast<int>(rng());
            if (rng() % 2) { a.push_back(v); b.push_back(v); }
            else { a.push_front(v); b.push_front(v); }
        }
        for (int step = 0; step < 60000; ++step) {
            unsigned op = rng() % 8;
            int v = static_cast<int>(rng());
            if (op == 0) { a.push_back(v); b.push_back(v); }
            else if (op == 1) { a.push_front(v); b.push_front(v); }
            else if (op == 2) {
                int p = rng() % (b.size() + 1);
                auto it = a.insert(a.begin() + p, v);
                b.insert(b.begin() + p, v);
                assert(it - a.begin() == p && *it == v);
            } else if (!b.empty()) {
                int p = rng() % b.size();
                if (op == 3) { a.pop_front(); b.pop_front(); }
                else if (op == 4) { a.pop_back(); b.pop_back(); }
                else if (op == 5) {
                    auto it = a.erase(a.begin() + p);
                    b.erase(b.begin() + p);
                    assert(it - a.begin() == p);
                    if (p != static_cast<int>(b.size())) assert(*it == b[p]);
                    else assert(it == a.end());
                } else if (op == 6) { a[p] = v; b[p] = v; }
                else {
                    assert(*(a.end() - static_cast<int>(b.size() - p)) == b[p]);
                    sjtu::deque<int>::const_iterator ci(a.begin() + p);
                    assert(ci == a.begin() + p);
                }
            }
            if (step % 1000 == 0) compare(a, b);
        }
        sjtu::deque<int> copy(a);
        compare(copy, b);
        other = copy;
        other = other;
        compare(other, b);
        while (!b.empty()) {
            if (rng() % 2) { a.pop_front(); b.pop_front(); }
            else { a.pop_back(); b.pop_back(); }
            if (b.size() % 1000 == 0) compare(a, b);
        }
    }
    {
        sjtu::deque<Value> values;
        for (int i = 0; i < 3000; ++i) values.push_back(Value(i));
        values.insert(values.begin() + 500, values[100]);
        assert(values[500].value == 100);
        values.erase(values.begin() + 1200);
        Value::budget = 15;
        throws<std::runtime_error>([&] { sjtu::deque<Value> failed(values); });
        assert(Value::alive == static_cast<int>(values.size()));
        Value::budget = -1;
        sjtu::deque<Value> copy(values);
        copy.clear();
        assert(Value::alive == static_cast<int>(values.size()));
    }
    assert(Value::alive == 0);
    std::cout << "All deque tests passed\n";
}
