#ifndef __AST_H
#define __AST_H

#include <cstdlib>
#include <memory>
#include <ostream>
#include <format>
#include <string>
#include <vector>
#include <utility>
#include <ranges>
#include "sem.H"


namespace AST {
class Node {
  public:
    virtual ~Node() = default;
    virtual std::ostream& print(std::ostream& os) const = 0;
    friend std::ostream& operator<<(std::ostream& os, const Node& node) { return node.print(os); }
    virtual std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) = 0;
    virtual void sem_pass2() {};
};

class Expr : public Node {};

class Int : public Expr {
    int value;
  public:
    Int(int _value) : value(_value) {}
    std::ostream& print(std::ostream& os) const override { return os << value; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        return std::pair<SEM::TypePtr, SEM::SubstitPtr>(std::make_shared<SEM::IntType>(), nullptr);
    }
};
class Bool : public Expr {
    bool value;
  public:
    Bool(bool _value) : value(_value) {}
    std::ostream& print(std::ostream& os) const override {
        return os << (value ? "true" : "false");
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        return std::pair<SEM::TypePtr, SEM::SubstitPtr>(std::make_shared<SEM::BoolType>(), nullptr);
    }
};
class Unit : public Expr {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "()"; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        return std::pair<SEM::TypePtr, SEM::SubstitPtr>(std::make_shared<SEM::UnitType>(), nullptr);
    }
};

class Identifier : public Expr {
  public:
    std::string name;
    Identifier(char* _name) : name(_name) { free(_name); }
    Identifier(const char* _name) : name(_name) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "Id(" << name << ")";
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        SEM::TypeSchemePtr scheme = env.get(name);
        if (scheme == nullptr) {
            throw std::runtime_error(std::format("Identifier {} is undefined.", name));
        }
        return std::pair<SEM::TypePtr, SEM::SubstitPtr>(scheme->instantiate(), nullptr);
    }
};

class Apply : public Expr {
    std::shared_ptr<Expr> func;
    std::shared_ptr<Expr> arg;
  public:
    Apply(Expr* _func, Expr* _arg) : func(_func), arg(_arg) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "Apply(" << *func << ", " << *arg << ")";
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        auto [func_type, s1] = func->infer_type(env);
        env.substitute(s1);

        auto [arg_type, s2] = arg->infer_type(env);
        env.substitute(s2);
        func_type->substitute(s2);

        SEM::TypePtr return_type = SEM::VarType::create();
        SEM::SubstitPtr s3 = func_type->unify(
            std::make_shared<SEM::FuncType>(arg_type, return_type)
        );
        return_type = return_type->substitute(s3);
        return std::pair(return_type, s1->compose(s2)->compose(s3));
    }
    void sem_pass2(SEM::Env &env) {
        auto id = std::dynamic_pointer_cast<Identifier>(func);
        if (id == nullptr || (id->name != "__eq" && id->name != "__neq")) return;
        auto [type, _] = arg->infer_type(env);
        if ((std::dynamic_pointer_cast<SEM::IntType>(type) == nullptr) &&
            (std::dynamic_pointer_cast<SEM::BoolType>(type) == nullptr)) {
            std::ostringstream oss;
            oss << "Op " << id->name <<  " should be called on ints or bools, got " << *type << ".";
            throw std::runtime_error(oss.str());
        }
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
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        auto [cond_type, s1] = cond->infer_type(env);
        SEM::SubstitPtr s2 = cond_type->unify(std::make_shared<SEM::BoolType>());
        env.substitute(s1->compose(s2));

        auto [then_type, s3] = then->infer_type(env);
        env.substitute(s3);

        auto [else_type, s4] = else_->infer_type(env);
        env.substitute(s4);

        SEM::SubstitPtr s5 = then_type->unify(else_type);
        env.substitute(s5);
        else_type = else_type->substitute(s5);
        return std::pair(else_type, s1->compose(s3)->compose(s4)->compose(s5));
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
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        auto [_, s] = expr->infer_type(env);
        return std::pair(nullptr, s);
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
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        auto [_, s1] = stmt->infer_type(env);
        env.substitute(s1);

        auto [expr_type, s2] = expr->infer_type(env);
        return std::pair(expr_type, s1->compose(s2));
    }
};

class Param : public Node {};
class NamedParam : public Param {
  public:
    std::string name;
    NamedParam(char* _name) : name(_name) { free(_name); }
    std::ostream& print(std::ostream& os) const override {
        return os << "NamedParam(" << name << ")";
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        return std::pair(SEM::VarType::create(), nullptr);
    }
};
class UnitParam : public Param {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "UnitParam"; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        return std::pair(std::make_shared<SEM::UnitType>(), nullptr);
    }
};

class Func : public Expr {
    std::shared_ptr<Param> param;
    std::shared_ptr<Expr> body;
  public:
    Func(Param* _param, Expr* _body) : param(_param), body(_body) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "func " << *param << " (\n" << *body << "\n)";
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        auto [param_type, _] = param->infer_type(env);

        auto named_param = std::dynamic_pointer_cast<NamedParam>(param);
        if (named_param != nullptr) {
            env.map.emplace(named_param->name, std::make_shared<SEM::TypeScheme>(param_type));
        }

        auto [body_type, s1] = body->infer_type(env);
        env.substitute(s1);
        param_type = param_type->substitute(s1);

        auto func_type = std::make_shared<SEM::FuncType>(param_type, body_type);
        return std::pair(func_type, s1);
    }
};
static Expr* desugar_func(std::vector<Param*>* params, Expr* body) {
    for (auto param : std::views::reverse(*params)) {
        body = new Func(param, body);
    }
    delete params;
    return body;
}

class Type : public Node {};
class IntType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "IntType"; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        return std::pair(std::make_shared<SEM::IntType>(), nullptr);
    }
};
class BoolType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "BoolType"; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        return std::pair(std::make_shared<SEM::BoolType>(), nullptr);
    }
};
class UnitType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "UnitType"; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        return std::pair(std::make_shared<SEM::UnitType>(), nullptr);
    }
};
class FuncType : public Type {
    std::shared_ptr<Type> arg_type;
    std::shared_ptr<Type> return_type;
  public:
    FuncType(Type* _arg_type, Type* _return_type)
        : arg_type(_arg_type), return_type(_return_type) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "FuncType(" << *arg_type  << " -> " << *return_type << ')';
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        auto sem_func_type = std::make_shared<SEM::FuncType>(
            arg_type->infer_type(env).first, return_type->infer_type(env).first
        );
        return std::pair(sem_func_type, nullptr);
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
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        SEM::TypePtr annot_type = (opt_type == nullptr) ?
            SEM::VarType::create() : opt_type->infer_type(env).first;
        env.map.emplace(name, std::make_shared<SEM::TypeScheme>(annot_type));

        auto [expr_type, s1] = expr->infer_type(env);
        SEM::SubstitPtr s2 = annot_type->substitute(s1)->unify(expr_type);
        expr_type = expr_type->substitute(s2);

        env.map.erase(name);
        s1->compose(s2);
        env.substitute(s1);

        SEM::TypeSchemePtr scheme = expr_type->generalize(env);
        env.map.emplace(name, scheme);
        return std::pair(std::make_shared<SEM::UnitType>(), s1);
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
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        env.add_builtin_functions();
        for (auto& binding : bindings) {
            binding->infer_type(env);
        }
        SEM::TypeSchemePtr main_scheme = env.get("main");
        if (main_scheme == nullptr) {
            throw std::runtime_error("main is undefined.");
        }
        if (main_scheme->free_vars().size() != 0) {
            throw std::runtime_error("main is ambiguously typed.");
        }
        auto main_type = std::make_shared<SEM::FuncType>(
            std::make_shared<SEM::UnitType>(), std::make_shared<SEM::IntType>()
        );
        main_scheme->type->unify(main_type);
        return std::pair(std::make_shared<SEM::UnitType>(), nullptr);
    }
};
}; // namespace AST

#endif
