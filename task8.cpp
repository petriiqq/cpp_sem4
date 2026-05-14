#include <iostream>
#include <map>
#include <unordered_map>
#include <string>
#include <stdexcept>

class ExpressionFactory;

class Expression {
public:
    virtual ~Expression() = default;
    virtual void   print() const                                        = 0;
    virtual double calculate(const std::map<std::string, double>& ctx) const = 0;
    virtual void   release()                                            = 0;
};

class Constant : public Expression {
public:
    Constant(double v, ExpressionFactory* f, bool permanent)
        : m_value(v), m_factory(f), m_permanent(permanent) {}

    void print() const override                                  { std::cout << m_value; }
    double calculate(const std::map<std::string, double>&) const override { return m_value; }

    double value()     const { return m_value; }
    bool   permanent() const { return m_permanent; }

    void release() override;

private:
    double             m_value;
    ExpressionFactory* m_factory;
    bool               m_permanent;
};

class Variable : public Expression {
public:
    Variable(const std::string& name, ExpressionFactory* f)
        : m_name(name), m_factory(f) {}

    void print() const override                                  { std::cout << m_name; }
    double calculate(const std::map<std::string, double>& ctx) const override {
        auto it = ctx.find(m_name);
        if (it == ctx.end())
            throw std::runtime_error("variable not bound: " + m_name);
        return it->second;
    }

    const std::string& name() const { return m_name; }

    void release() override;

private:
    std::string        m_name;
    ExpressionFactory* m_factory;
};

class BinaryOp : public Expression {
public:
    BinaryOp(Expression* l, Expression* r) : m_left(l), m_right(r) {}
    ~BinaryOp() override {
        if (m_left)  m_left->release();
        if (m_right) m_right->release();
    }

    void release() override { delete this; }

protected:
    Expression* m_left;
    Expression* m_right;
};

class Addition : public BinaryOp {
public:
    using BinaryOp::BinaryOp;
    void print() const override {
        std::cout << "("; m_left->print(); std::cout << " + "; m_right->print(); std::cout << ")";
    }
    double calculate(const std::map<std::string, double>& ctx) const override {
        return m_left->calculate(ctx) + m_right->calculate(ctx);
    }
};

class Subtraction : public BinaryOp {
public:
    using BinaryOp::BinaryOp;
    void print() const override {
        std::cout << "("; m_left->print(); std::cout << " - "; m_right->print(); std::cout << ")";
    }
    double calculate(const std::map<std::string, double>& ctx) const override {
        return m_left->calculate(ctx) - m_right->calculate(ctx);
    }
};

class Multiplication : public BinaryOp {
public:
    using BinaryOp::BinaryOp;
    void print() const override {
        std::cout << "("; m_left->print(); std::cout << " * "; m_right->print(); std::cout << ")";
    }
    double calculate(const std::map<std::string, double>& ctx) const override {
        return m_left->calculate(ctx) * m_right->calculate(ctx);
    }
};

class Division : public BinaryOp {
public:
    using BinaryOp::BinaryOp;
    void print() const override {
        std::cout << "("; m_left->print(); std::cout << " / "; m_right->print(); std::cout << ")";
    }
    double calculate(const std::map<std::string, double>& ctx) const override {
        double r = m_right->calculate(ctx);
        if (r == 0.0) throw std::runtime_error("division by zero");
        return m_left->calculate(ctx) / r;
    }
};

class ExpressionFactory {
public:
    ExpressionFactory() {
        for (int i = -5; i <= 256; ++i) {
            auto* c = new Constant(static_cast<double>(i), this, true);
            m_constants[static_cast<double>(i)] = { c, 0 };
        }
    }

    ~ExpressionFactory() {
        for (auto& kv : m_constants) delete kv.second.expr;
        for (auto& kv : m_variables) delete kv.second.expr;
    }

    ExpressionFactory(const ExpressionFactory&)            = delete;
    ExpressionFactory& operator=(const ExpressionFactory&) = delete;

    Constant* createConstant(double value) {
        auto it = m_constants.find(value);
        if (it != m_constants.end()) {
            if (!it->second.expr->permanent()) ++it->second.refCount;
            return it->second.expr;
        }
        auto* c = new Constant(value, this, false);
        m_constants[value] = { c, 1 };
        return c;
    }

    Variable* createVariable(const std::string& name) {
        auto it = m_variables.find(name);
        if (it != m_variables.end()) {
            ++it->second.refCount;
            return it->second.expr;
        }
        auto* v = new Variable(name, this);
        m_variables[name] = { v, 1 };
        return v;
    }

    void releaseConstant(Constant* c) {
        if (c->permanent()) return;
        auto it = m_constants.find(c->value());
        if (it == m_constants.end()) return;
        if (--it->second.refCount == 0) {
            delete it->second.expr;
            m_constants.erase(it);
        }
    }
    void releaseVariable(Variable* v) {
        auto it = m_variables.find(v->name());
        if (it == m_variables.end()) return;
        if (--it->second.refCount == 0) {
            delete it->second.expr;
            m_variables.erase(it);
        }
    }

private:
    template <typename T>
    struct Entry { T* expr; int refCount; };

    std::map<double, Entry<Constant>>           m_constants;
    std::unordered_map<std::string, Entry<Variable>> m_variables;
};

void Constant::release() { m_factory->releaseConstant(this); }
void Variable::release() { m_factory->releaseVariable(this); }

int main() {
    ExpressionFactory factory;

    Constant* c = factory.createConstant(2);
    Variable* v = factory.createVariable("x");
    Addition* expression = new Addition(c, v);

    std::map<std::string, double> context;
    context["x"] = 3;

    std::cout << "Expression: ";
    expression->print();
    std::cout << " = " << expression->calculate(context) << '\n';

    delete expression;

    Expression* e =
        new Division(
            new Multiplication(
                new Addition( factory.createConstant(2), factory.createVariable("x") ),
                new Subtraction( factory.createVariable("y"), factory.createConstant(1) )
            ),
            factory.createVariable("x")
        );

    context["y"] = 10;
    std::cout << "Expression: ";
    e->print();
    std::cout << " = " << e->calculate(context) << '\n';

    delete e;

    auto* a1 = factory.createConstant(7);
    auto* a2 = factory.createConstant(7);
    std::cout << "createConstant(7) shared: " << std::boolalpha
              << (a1 == a2) << '\n';

    auto* x1 = factory.createVariable("foo");
    auto* x2 = factory.createVariable("foo");
    std::cout << "createVariable(\"foo\") shared: " << (x1 == x2) << '\n';

    a1->release(); a2->release();
    x1->release(); x2->release();

    return 0;
}
