#include <iostream>
#include <cassert>
#include <cstddef>

template <typename Derived>
class less_than_comparable {
public:
    friend bool operator>(const Derived& a, const Derived& b)  { return  b < a; }
    friend bool operator<=(const Derived& a, const Derived& b) { return !(b < a); }
    friend bool operator>=(const Derived& a, const Derived& b) { return !(a < b); }
    friend bool operator==(const Derived& a, const Derived& b) { return !(a < b) && !(b < a); }
    friend bool operator!=(const Derived& a, const Derived& b) { return  (a < b) ||  (b < a); }
};

template <typename Derived>
class counter {
public:
    counter()                            { ++count_ref(); }
    counter(const counter&)              { ++count_ref(); }
    counter(counter&&) noexcept          { ++count_ref(); }
    counter& operator=(const counter&) = default;
    counter& operator=(counter&&) noexcept = default;
    ~counter()                           { --count_ref(); }

    static std::size_t count() { return count_ref(); }

private:
    static std::size_t& count_ref() {
        static std::size_t c = 0;
        return c;
    }
};

class Number : public less_than_comparable<Number>,
               public counter<Number> {
public:
    Number(int value) : m_value{value} {}
    int value() const { return m_value; }
    bool operator<(const Number& other) const { return m_value < other.m_value; }
private:
    int m_value;
};

int main() {
    Number one{1};
    Number two{2};
    Number three{3};
    Number four{4};

    assert(one   >= one);
    assert(three <= four);
    assert(two   == two);
    assert(three >  two);
    assert(one   <  two);
    assert(one   != two);

    std::cout << "Count: " << counter<Number>::count() << std::endl;

    {
        Number tmp{100};
        std::cout << "Count after creating tmp: "
                  << counter<Number>::count() << std::endl;
    }
    std::cout << "Count after tmp destroyed:  "
              << counter<Number>::count() << std::endl;

    return 0;
}
