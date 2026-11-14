#ifndef __AST_H
#define __AST_H

#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace AST {
class Node {
  public:
    virtual ~Node() = default;
};

class Expr : public Node {};

class Int : public Expr {
    int value;
  public:
    Int(int _value) : value(_value) {}
};
class Bool : public Expr {
    bool value;
  public:
    Bool(bool _value) : value(_value) {}
};
class Unit : public Expr {};

class Identifier : public Expr {
    std::string name;
  public:
    Identifier(char* _name) : name(_name) { free(_name); }
    Identifier(const char* _name) : name(_name) {}
};

class Apply : public Expr {
    std::shared_ptr<Expr> left;
    std::shared_ptr<Expr> right;
  public:
    Apply(Expr* _left, Expr* _right) : left(_left), right(_right) {}
};

class Unary : public Expr {
    std::string op;
    std::shared_ptr<Expr> expr;
  public:
    Unary(const char* _op, Expr* _expr) : op(_op), expr(_expr) {}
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
};

class Stmt : public Node {};
class ExprStmt : public Stmt {
    std::shared_ptr<Expr> expr;
  public:
    ExprStmt(Expr* _expr) : expr(_expr) {}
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
};

class Param : public Node {};
class NamedParam : public Param {
    std::string name;
  public:
    NamedParam(char* _name) : name(_name) { free(_name); }
};
class UnitParam : public Param {};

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
};

class Type : public Node {};
class IntType : public Type {};
class BoolType : public Type {};
class UnitType : public Type {};
class FuncType : public Type {
    std::shared_ptr<Type> left;
    std::shared_ptr<Type> right;
  public:
    FuncType(Type* _left, Type* _right) : left(_left), right(_right) {}
};

class Binding : public Stmt {
    std::string name;
    std::shared_ptr<Type> opt_type;
    std::shared_ptr<Expr> expr;
  public:
    Binding(char* _name, Type* _opt_type, Expr* _expr)
        : name(_name), opt_type(_opt_type), expr(_expr) { free(_name); }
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
};
}; // namespace AST

#endif
