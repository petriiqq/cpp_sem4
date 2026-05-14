#include <iostream>
#include <string>
#include <vector>
#include <unordered_set>
#include <memory>
#include <algorithm>

class SetImpl {
public:
    virtual ~SetImpl() = default;
    virtual void              insert(int x)               = 0;
    virtual void              erase(int x)                = 0;
    virtual bool              has(int x)              const = 0;
    virtual std::size_t       count()                 const = 0;
    virtual std::vector<int>  snapshot()              const = 0;
    virtual const char*       name()                  const = 0;
};

class ArrayImpl : public SetImpl {
public:
    void insert(int x) override {
        if (std::find(m_v.begin(), m_v.end(), x) == m_v.end())
            m_v.push_back(x);
    }
    void erase(int x) override {
        m_v.erase(std::remove(m_v.begin(), m_v.end(), x), m_v.end());
    }
    bool             has(int x)   const override { return std::find(m_v.begin(), m_v.end(), x) != m_v.end(); }
    std::size_t      count()      const override { return m_v.size(); }
    std::vector<int> snapshot()   const override { return m_v; }
    const char*      name()       const override { return "ArrayImpl"; }
private:
    std::vector<int> m_v;
};

class HashImpl : public SetImpl {
public:
    void insert(int x) override { m_s.insert(x); }
    void erase(int x)  override { m_s.erase(x); }
    bool             has(int x) const override { return m_s.count(x) > 0; }
    std::size_t      count()    const override { return m_s.size(); }
    std::vector<int> snapshot() const override { return { m_s.begin(), m_s.end() }; }
    const char*      name()     const override { return "HashImpl"; }
private:
    std::unordered_set<int> m_s;
};

class Set {
public:
    static constexpr std::size_t kSwitchUp   = 8;
    static constexpr std::size_t kSwitchDown = 4;

    Set() : m_impl(std::make_unique<ArrayImpl>()) {}

    Set(const Set& other) {
        if (other.m_impl->name() == std::string("HashImpl"))
            m_impl = std::make_unique<HashImpl>();
        else
            m_impl = std::make_unique<ArrayImpl>();
        for (int x : other.m_impl->snapshot()) m_impl->insert(x);
    }
    Set(Set&&) noexcept = default;
    Set& operator=(Set other) noexcept { swap(other); return *this; }
    void swap(Set& other) noexcept     { m_impl.swap(other.m_impl); }

    void add(int x) {
        m_impl->insert(x);
        rebalance();
    }
    void remove(int x) {
        m_impl->erase(x);
        rebalance();
    }
    bool        contains(int x) const { return m_impl->has(x); }
    std::size_t size()          const { return m_impl->count(); }
    const char* implName()      const { return m_impl->name(); }

    Set unionWith(const Set& other) const {
        Set r;
        for (int x : m_impl->snapshot())       r.add(x);
        for (int x : other.m_impl->snapshot()) r.add(x);
        return r;
    }

    Set intersectionWith(const Set& other) const {
        Set r;
        for (int x : m_impl->snapshot())
            if (other.contains(x)) r.add(x);
        return r;
    }

    void print() const {
        auto v = m_impl->snapshot();
        std::sort(v.begin(), v.end());
        std::cout << '{';
        for (std::size_t i = 0; i < v.size(); ++i) {
            if (i) std::cout << ", ";
            std::cout << v[i];
        }
        std::cout << "}  [" << m_impl->name() << ", size=" << v.size() << "]\n";
    }

private:
    std::unique_ptr<SetImpl> m_impl;

    void rebalance() {
        std::string cur = m_impl->name();
        if (cur == "ArrayImpl" && m_impl->count() > kSwitchUp) {
            switchTo(std::make_unique<HashImpl>());
        } else if (cur == "HashImpl" && m_impl->count() <= kSwitchDown) {
            switchTo(std::make_unique<ArrayImpl>());
        }
    }
    void switchTo(std::unique_ptr<SetImpl> next) {
        for (int x : m_impl->snapshot()) next->insert(x);
        m_impl = std::move(next);
    }
};

int main() {
    Set s;
    std::cout << "Старт: ";  s.print();

    for (int i = 1; i <= 5; ++i) s.add(i);
    std::cout << "После 5 добавлений: ";   s.print();

    for (int i = 6; i <= 12; ++i) s.add(i);
    std::cout << "После 12 добавлений: ";  s.print();

    for (int i = 12; i >= 5; --i) s.remove(i);
    std::cout << "После удалений до ~4 элементов: ";
    s.print();

    Set a, b;
    for (int x : {1, 2, 3, 4, 5})       a.add(x);
    for (int x : {4, 5, 6, 7, 8, 9, 10,
                  11, 12, 13, 14, 15})   b.add(x);

    std::cout << "\nA = "; a.print();
    std::cout << "B = ";   b.print();

    Set u = a.unionWith(b);
    std::cout << "A ∪ B = "; u.print();

    Set i = a.intersectionWith(b);
    std::cout << "A ∩ B = "; i.print();

    return 0;
}
