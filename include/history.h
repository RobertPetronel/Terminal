#pragma once
#include <vector>

template<typename T>
class History {
    std::vector<T> items;
public:
    void push(const T& v) { items.push_back(v); }
    const T& get(size_t index) const { return items.at(index); }
    size_t size() const { return items.size(); }
    bool empty() const { return items.empty(); }
    std::vector<T> recent(const size_t n) const
    {
        std::vector<T> out;
        if (n == 0) return out;
        size_t start = items.size() > n ? items.size() - n : 0;
        for (size_t i = start; i < items.size(); ++i) out.push_back(items[i]);
        return out;
    }
};
