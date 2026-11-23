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

static Expr* get_unary_call(const char* op_name, Expr* expr) {
    Identifier* op = new Identifier(op_name);
    return new Apply(op, expr);
}
static Expr* get_binary_call(const char* op_name, Expr* left, Expr* right) {
    Identifier* op = new Identifier(op_name);
    return new Apply(new Apply(op, left), right);
}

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

class StmtThenExpr: public Expr {
    std::shared_ptr<Stmt> stmt;
    std::shared_ptr<Expr> expr;
  public:
    StmtThenExpr(Stmt* _stmt, Expr* _expr) : stmt(_stmt), expr(_expr) {}
    std::ostream& print(std::ostream& os) const override {
        return os << *stmt << *expr;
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
    std::shared_ptr<Expr> expr;
  public:
    Func(std::vector<Param*>* _params, Expr* _expr) : expr(_expr) {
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
        return os << " (\n" << *expr << "\n)";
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
