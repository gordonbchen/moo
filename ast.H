#ifndef __AST_H
#define __AST_H

#include <cstdlib>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

namespace AST {
class Node {
  public:
    virtual ~Node() = default;
    virtual std::ostream& print(std::ostream& os) const = 0;
    friend std::ostream& operator<<(std::ostream& os, const Node& node) {
        return node.print(os);
    }
};

class Expr : public Node {};

class Int : public Expr {
    int value;
  public:
    Int(int _value) : value(_value) {}
    std::ostream& print(std::ostream& os) const override { return os << value; }
};
class Bool : public Expr {
    bool value;
  public:
    Bool(bool _value) : value(_value) {}
    std::ostream& print(std::ostream& os) const override {
        return os << (value ? "true" : "false");
    }
};
class Unit : public Expr {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "()"; }
};

class Identifier : public Expr {
    std::string name;
  public:
    Identifier(char* _name) : name(_name) { free(_name); }
    Identifier(const char* _name) : name(_name) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "Id(" << name << ")";
    }
};

class Apply : public Expr {
    std::shared_ptr<Expr> left;
    std::shared_ptr<Expr> right;
  public:
    Apply(Expr* _left, Expr* _right) : left(_left), right(_right) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "Apply(" << *left << ", " << *right << ")";
    }
};

class Unary : public Expr {
    std::string op;
    std::shared_ptr<Expr> expr;
  public:
    Unary(const char* _op, Expr* _expr) : op(_op), expr(_expr) {}
    std::ostream& print(std::ostream& os) const override {
        return os << '(' << op << *expr << ')';
    }
};
class Negate : public Unary {
  public:
    Negate(Expr* _expr) : Unary("-", _expr) {}
};
class Not : public Unary {
  public:
    Not(Expr* _expr) : Unary("!", _expr) {}
};

class Binary : public Expr {
    std::string op;
    std::shared_ptr<Expr> left;
    std::shared_ptr<Expr> right;
  public:
    Binary(const char* _op, Expr* _left, Expr* _right) : op(_op), left(_left), right(_right) {}
    std::ostream& print(std::ostream& os) const override {
        return os << '(' << *left << ' ' << op << ' ' << *right << ')';
    }
};
class Or : public Binary {
  public:
    Or(Expr* _left, Expr* _right) : Binary("or", _left, _right) {}
};
class And : public Binary {
  public:
    And(Expr* _left, Expr* _right) : Binary("and", _left, _right) {}
};
class EQ : public Binary {
  public:
    EQ(Expr* _left, Expr* _right) : Binary("==", _left, _right) {}
};
class NEQ : public Binary {
  public:
    NEQ(Expr* _left, Expr* _right) : Binary("!=", _left, _right) {}
};
class LT : public Binary {
  public:
    LT(Expr* _left, Expr* _right) : Binary("<", _left, _right) {}
};
class GT : public Binary {
  public:
    GT(Expr* _left, Expr* _right) : Binary(">", _left, _right) {}
};
class LTE : public Binary {
  public:
    LTE(Expr* _left, Expr* _right) : Binary("<=", _left, _right) {}
};
class GTE : public Binary {
  public:
    GTE(Expr* _left, Expr* _right) : Binary(">=", _left, _right) {}
};
class Add : public Binary {
  public:
    Add(Expr* _left, Expr* _right) : Binary("+", _left, _right) {}
};
class Sub : public Binary {
  public:
    Sub(Expr* _left, Expr* _right) : Binary("-", _left, _right) {}
};
class Mul : public Binary {
  public:
    Mul(Expr* _left, Expr* _right) : Binary("*", _left, _right) {}
};
class Div : public Binary {
  public:
    Div(Expr* _left, Expr* _right) : Binary("/", _left, _right) {}
};

class IfTE : public Expr {
    std::shared_ptr<Expr> cond;
    std::shared_ptr<Expr> then;
    std::shared_ptr<Expr> else_;
  public:
    IfTE(Expr* _cond, Expr* _then, Expr* _else) : cond(_cond), then(_then), else_(_else) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "(if " << *cond << " then " << *then << " else " << *else_ << ")";
    }
};

class Stmt : public Node {};
class ExprStmt : public Stmt {
    std::shared_ptr<Expr> expr;
  public:
    ExprStmt(Expr* _expr) : expr(_expr) {}
    std::ostream& print(std::ostream& os) const override {
        return os << *expr << ";\n";
    }
};

class Block : public Expr {
    std::vector<std::shared_ptr<Stmt>> stmts;
    std::shared_ptr<Expr> expr;
  public:
    Block(std::vector<Stmt*>* _stmts, Expr* _expr) : expr(_expr) {
        stmts.reserve(_stmts->size());
        for (Stmt* stmt : *_stmts) {
            stmts.emplace_back(stmt);
        }
        delete _stmts;
    }
    std::ostream& print(std::ostream& os) const override {
        os << "{\n";
        for (std::size_t i = 0; i < stmts.size(); ++i) {
            os << *stmts[i];
        }
        return os << *expr << "\n}";
    }
};

class Param : public Node {};
class NamedParam : public Param {
    std::string name;
  public:
    NamedParam(char* _name) : name(_name) { free(_name); }
    std::ostream& print(std::ostream& os) const override {
        return os << "NamedParam(" << name << ")";
    }
};
class UnitParam : public Param {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "UnitParam"; }
};

class Func : public Expr {
    std::vector<std::shared_ptr<Param>> params;
    std::shared_ptr<Block> block;
  public:
    Func(std::vector<Param*>* _params, Block* _block) : block(_block) {
        params.reserve(_params->size());
        for (Param* param : *_params) {
            params.emplace_back(param);
        }
        delete _params;
    }
    std::ostream& print(std::ostream& os) const override {
        os << "func ";
        for (std::size_t i = 0; i < params.size(); ++i) {
            if (i) os << ", ";
            os << *params[i];
        }
        return os << ' ' << *block;
    }
};

class Type : public Node {};
class IntType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "IntType"; }
};
class BoolType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "BoolType"; }
};
class UnitType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "UnitType"; }
};
class FuncType : public Type {
    std::shared_ptr<Type> left;
    std::shared_ptr<Type> right;
  public:
    FuncType(Type* _left, Type* _right) : left(_left), right(_right) {}
    std::ostream& print(std::ostream& os) const override {
        return os << '(' << *left  << " -> " << *right << ')';
    }
};

class Binding : public Stmt {
    std::string name;
    std::shared_ptr<Type> opt_type;
    std::shared_ptr<Expr> expr;
  public:
    Binding(char* _name, Type* _opt_type, Expr* _expr)
        : name(_name), opt_type(_opt_type), expr(_expr) { free(_name); }
    std::ostream& print(std::ostream& os) const override {
        os << name;
        if (opt_type) { os << ": " << *opt_type; }
        return os << " = " << *expr << ";\n";
    }
};

class Program : public Node {
    std::vector<std::shared_ptr<Binding>> bindings;
  public:
    Program(std::vector<Binding*>* _bindings) {
        bindings.reserve(_bindings->size());
        for (Binding* binding : *_bindings) {
            bindings.emplace_back(binding);
        }
        delete _bindings;
    }
    std::ostream& print(std::ostream& os) const override {
        for (std::size_t i = 0; i < bindings.size(); ++i) {
            os << *bindings[i] << '\n';
        }
        return os;
    }
};
}; // namespace AST

#endif
