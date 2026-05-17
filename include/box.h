#pragma once

template<typename T>
class Box {
    T val;
public:
    Box() = default;
    explicit Box(const T& v) : val(v) {}
    T get() const { return val; }
    void set(const T& v) { val = v; }
};
