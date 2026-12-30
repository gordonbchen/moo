#ifndef __AST_H
#define __AST_H

#include <cstdlib>
#include <memory>
#include <ostream>
#include <format>
#include <sstream>
#include <string>
#include <vector>
#include <utility>
#include <ranges>
#include <iostream>
#include "sem.H"
#include "codegen.H"


namespace AST {
class Node : public std::enable_shared_from_this<Node> {
  public:
    SEM::TypePtr inferred_type;
    virtual ~Node() = default;
    virtual std::ostream& print(std::ostream& os) const = 0;
    friend std::ostream& operator<<(std::ostream& os, const Node& node) { return node.print(os); }
    virtual std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) = 0;
    void substitute(SEM::SubstitPtr substit) {
        if (inferred_type == nullptr) {
            std::ostringstream oss;
            oss << "No inferred type on node: " << this;
            throw std::runtime_error(oss.str());
        }
        inferred_type = inferred_type->substitute(substit);
        substitute_hook(substit);
    }
    virtual void substitute_hook(SEM::SubstitPtr substit) {}
    virtual llvm::Value* codegen(IR::Code& code) { return nullptr; };
};

class Expr : public Node {};

class Int : public Expr {
    int value;
  public:
    Int(int _value) : value(_value) {}
    std::ostream& print(std::ostream& os) const override { return os << value; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        inferred_type = std::make_shared<SEM::IntType>();
        return std::pair(inferred_type, std::make_shared<SEM::Substit>());
    }
    llvm::Value* codegen(IR::Code& code) override {
        return llvm::ConstantInt::get(code.builder.getInt32Ty(), value, true);
    };
};
class Bool : public Expr {
    bool value;
  public:
    Bool(bool _value) : value(_value) {}
    std::ostream& print(std::ostream& os) const override {
        return os << (value ? "true" : "false");
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        inferred_type = std::make_shared<SEM::BoolType>();
        return std::pair(inferred_type, std::make_shared<SEM::Substit>());
    }
    llvm::Value* codegen(IR::Code& code) override {
        return llvm::ConstantInt::getBool(code.context, value);
    };
};
class Unit : public Expr {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "()"; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        inferred_type = std::make_shared<SEM::UnitType>();
        return std::pair(inferred_type, std::make_shared<SEM::Substit>());
    }
    llvm::Value* codegen(IR::Code& code) override { return code.builder.getFalse(); };
};

class Identifier : public Expr {
    std::string name;
    SEM::BindingId binding_id = -1;
  public:
    Identifier(char* _name) : name(_name) { free(_name); }
    Identifier(const char* _name) : name(_name) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "Id(" << name << ")";
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        auto [id, scheme] = env.get_name(name, true, true);
        binding_id = id;
        if (scheme == nullptr) {
            throw std::runtime_error(std::format("'{}' is undefined.", name));
        }
        inferred_type = scheme->instantiate();
        return std::pair(inferred_type, std::make_shared<SEM::Substit>());
    }
    llvm::Value* codegen(IR::Code& code) override;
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
        func_type = func_type->substitute(s2);

        SEM::TypePtr return_type = SEM::VarType::create();
        SEM::SubstitPtr s3 = func_type->unify(
            std::make_shared<SEM::FuncType>(arg_type, return_type)
        );
        return_type = return_type->substitute(s3);
        inferred_type = return_type;
        return std::pair(return_type, s1->compose(s2)->compose(s3));
    }
    void substitute_hook(SEM::SubstitPtr substit) override {
        func->substitute(substit);
        arg->substitute(substit);
    }
    llvm::Value* codegen(IR::Code& code) override {
        auto sig = std::dynamic_pointer_cast<SEM::FuncType>(code.resolve_type(func->inferred_type))
            ->llvm_signature(code.context);
        llvm::Value* closure = func->codegen(code);
        llvm::Value* env = code.builder.CreateExtractValue(closure, 0);
        llvm::Value* llvm_func = code.builder.CreateExtractValue(closure, 1);
        return code.builder.CreateCall(sig, llvm_func, {env, arg->codegen(code)});
    };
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

        SEM::SubstitPtr s5 = then_type->substitute(s4)->unify(else_type);
        env.substitute(s5);
        else_type = else_type->substitute(s5);
        inferred_type = else_type;
        return std::pair(else_type, s1->compose(s3)->compose(s4)->compose(s5));
    }
    void substitute_hook(SEM::SubstitPtr substit) override {
        cond->substitute(substit);
        then->substitute(substit);
        else_->substitute(substit);
    }
    llvm::Value* codegen(IR::Code& code) override {
        llvm::Function* func = code.builder.GetInsertBlock()->getParent();
        llvm::BasicBlock* then_block = llvm::BasicBlock::Create(code.context, "then", func);
        llvm::BasicBlock* else_block = llvm::BasicBlock::Create(code.context, "else", func);
        llvm::BasicBlock* merge_block = llvm::BasicBlock::Create(code.context, "merge", func);

        llvm::Value* cond_value = cond->codegen(code);
        code.builder.CreateCondBr(cond_value, then_block, else_block);

        code.builder.SetInsertPoint(then_block);
        llvm::Value* then_value = then->codegen(code);
        llvm::BasicBlock* last_then_block = code.builder.GetInsertBlock();
        code.builder.CreateBr(merge_block);

        code.builder.SetInsertPoint(else_block);
        llvm::Value* else_value = else_->codegen(code);
        llvm::BasicBlock* last_else_block = code.builder.GetInsertBlock();
        code.builder.CreateBr(merge_block);

        code.builder.SetInsertPoint(merge_block);
        llvm::Type* type = code.resolve_type(inferred_type)->llvm_type(code.context);
        llvm::PHINode* phi = code.builder.CreatePHI(type, 2, "merged");
        phi->addIncoming(then_value, last_then_block);
        phi->addIncoming(else_value, last_else_block);
        return phi;
    };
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
        inferred_type = std::make_shared<SEM::UnitType>();
        return std::pair(inferred_type, s);
    }
    void substitute_hook(SEM::SubstitPtr substit) override { expr->substitute(substit); }
    llvm::Value* codegen(IR::Code& code) override { return expr->codegen(code); };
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
        inferred_type = expr_type;
        return std::pair(expr_type, s1->compose(s2));
    }
    void substitute_hook(SEM::SubstitPtr substit) override {
        stmt->substitute(substit);
        expr->substitute(substit);
    }
    llvm::Value* codegen(IR::Code& code) override {
        stmt->codegen(code);
        return expr->codegen(code);
    };
};

class Block : public Expr {
    std::shared_ptr<Expr> expr;
  public:
    Block(Expr* _expr) : expr(_expr) {}
    std::ostream& print(std::ostream& os) const override {
        return os << '(' << *expr << ')';
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        env.new_scope();
        auto [expr_type, s] = expr->infer_type(env);
        env.pop_scope();
        inferred_type = expr_type;
        return std::pair(expr_type, s);
    }
    void substitute_hook(SEM::SubstitPtr substit) override { expr->substitute(substit); }
    llvm::Value* codegen(IR::Code& code) override {
        code.new_scope();
        llvm::Value* value = expr->codegen(code);
        code.pop_scope();
        return value;
    };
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
        inferred_type = SEM::VarType::create();
        return std::pair(inferred_type, std::make_shared<SEM::Substit>());
    }
};
class UnitParam : public Param {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "UnitParam"; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        inferred_type = std::make_shared<SEM::UnitType>();
        return std::pair(inferred_type, std::make_shared<SEM::Substit>());
    }
};

class Func : public Expr {
    std::shared_ptr<Param> param;
    std::shared_ptr<Expr> body;
    SEM::BindingId named_param_binding_id = -1;
    std::unordered_map<std::string, llvm::Function*> specialized;
  public:
    SEM::Captures captures;
    Func(Param* _param, Expr* _body) : param(_param), body(_body) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "func " << *param << " (\n" << *body << "\n)";
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        env.new_scope(&captures);
        auto [param_type, _] = param->infer_type(env);
        auto named_param = std::dynamic_pointer_cast<NamedParam>(param);
        if (named_param != nullptr) {
            named_param_binding_id = env.add_name(
                named_param->name, std::make_shared<SEM::TypeScheme>(param_type), -1
            );
        }

        auto [body_type, s1] = body->infer_type(env);
        env.pop_scope();
        env.substitute(s1);
        param_type = param_type->substitute(s1);

        auto func_type = std::make_shared<SEM::FuncType>(param_type, body_type);
        inferred_type = func_type;
        return std::pair(inferred_type, s1);
    }
    void substitute_hook(SEM::SubstitPtr substit) override {
        param->substitute(substit);
        body->substitute(substit);
    }
    llvm::Value* codegen(IR::Code& code) override {
        auto type = std::dynamic_pointer_cast<SEM::FuncType>(code.resolve_type(inferred_type));
        llvm::Function* func = get_specialized(code, type, code.scope, "moo.lambda", -1);
        llvm::Value* env = captures.to_env(code);
        return code.make_closure(func, env);
    }
    llvm::Function* get_specialized(
        IR::Code& code, SEM::FuncTypePtr type, IR::ScopePtr decl_scope,
        const std::string& name, SEM::BindingId binding_id
    ) {
        // Get cached specialization if exists.
        std::ostringstream oss;
        oss << *type << ':' << decl_scope->scope_id;
        std::string cache_key = oss.str();
        auto it = specialized.find(cache_key);
        if (it != specialized.end()) { return it->second; }

        // Specialize type.
        SEM::SubstitPtr old_substit = code.substit;
        auto substit = code.resolve_type(inferred_type)->unify(type);
        code.substit = std::make_shared<SEM::Substit>(*old_substit)->compose(substit);

        // Declare func.
        std::string spec_name = std::format("{}.{}.{}", name, binding_id, cache_key);
        llvm::Function* func = llvm::Function::Create(
            type->llvm_signature(code.context), llvm::Function::ExternalLinkage,
            spec_name, code.module
        );
        specialized.emplace(cache_key, func);

        // Codegen body.
        IR::ScopePtr old_scope = code.scope;
        code.scope = decl_scope;

        llvm::IRBuilderBase::InsertPointGuard guard(code.builder);
        llvm::BasicBlock* block = llvm::BasicBlock::Create(code.context, "entry", func);
        code.builder.SetInsertPoint(block);

        code.new_scope();
        if (binding_id != -1) {
            code.scope->add_symbol(binding_id, code.make_closure(func, func->getArg(0)));
        }
        captures.unpack_env(func->getArg(0), code);

        code.new_scope();
        auto named_param = std::dynamic_pointer_cast<NamedParam>(param);
        if (named_param != nullptr) {
            code.scope->add_symbol(named_param_binding_id, func->getArg(1));
        }

        llvm::Value* body_val = body->codegen(code);
        code.builder.CreateRet(body_val);

        code.scope = old_scope;
        code.substit = old_substit;
        return func;
    }
};
static Expr* desugar_func(std::vector<Param*>* params, Expr* body) {
    for (auto param : std::views::reverse(*params)) {
        body = new Func(param, body);
    }
    delete params;
    return body;
}
inline llvm::Value* Identifier::codegen(IR::Code& code) {
    IR::Symbol symbol = code.scope->get_symbol(binding_id);
    if (std::holds_alternative<llvm::Value*>(symbol)) {
        return std::get<llvm::Value*>(symbol);
    }

    IR::NamedFunc named_func = std::get<IR::NamedFunc>(symbol);
    auto func_type = std::dynamic_pointer_cast<SEM::FuncType>(code.resolve_type(inferred_type));
    auto func = named_func.func->get_specialized(
        code, func_type, named_func.decl_scope.lock(), name, binding_id
    );
    return code.make_closure(func, named_func.env);
};

class Type : public Node {};
class IntType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "IntType"; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        inferred_type = std::make_shared<SEM::IntType>();
        return std::pair(inferred_type, std::make_shared<SEM::Substit>());
    }
};
class BoolType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "BoolType"; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        inferred_type = std::make_shared<SEM::BoolType>();
        return std::pair(inferred_type, std::make_shared<SEM::Substit>());
    }
};
class UnitType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "UnitType"; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        inferred_type = std::make_shared<SEM::UnitType>();
        return std::pair(inferred_type, std::make_shared<SEM::Substit>());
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
        inferred_type = sem_func_type;
        return std::pair(inferred_type, std::make_shared<SEM::Substit>());
    }
    void substitute_hook(SEM::SubstitPtr substit) override {
        arg_type->substitute(substit);
        return_type->substitute(substit);
    }
};

class Binding : public Stmt {
    std::string name;
    std::shared_ptr<Type> opt_type;
    std::shared_ptr<Expr> expr;
    SEM::BindingId binding_id = -1;
  public:
    Binding(char* _name, Type* _opt_type, Expr* _expr)
        : name(_name), opt_type(_opt_type), expr(_expr) { free(_name); }
    std::ostream& print(std::ostream& os) const override {
        os << name;
        if (opt_type) { os << ": " << *opt_type; }
        return os << " = " << *expr << ";\n";
    }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        if (env.get_name(name, false, false).second != nullptr) {
            throw std::runtime_error(std::format("'{}' is already defined in this scope", name));
        }

        SEM::TypePtr annot_type = (opt_type == nullptr) ?
            SEM::VarType::create() : opt_type->infer_type(env).first;

        binding_id = -1;
        auto func = std::dynamic_pointer_cast<Func>(expr);
        if (func != nullptr) {
            env.new_scope();
            binding_id = env.add_name(name, std::make_shared<SEM::TypeScheme>(annot_type), -1);
        }
        auto [expr_type, s1] = expr->infer_type(env);
        if (func != nullptr) { env.pop_scope(); }

        SEM::SubstitPtr s2 = annot_type->substitute(s1)->unify(expr_type);
        expr_type = expr_type->substitute(s2);

        s1->compose(s2);
        env.substitute(s1);

        SEM::TypeSchemePtr scheme = expr_type->generalize(env);
        binding_id = env.add_name(name, scheme, binding_id);
        inferred_type = std::make_shared<SEM::UnitType>();
        return std::pair(inferred_type, s1);
    }
    void substitute_hook(SEM::SubstitPtr substit) override {
        if (opt_type) { opt_type->substitute(substit); }
        expr->substitute(substit);
    }
    llvm::Value* codegen(IR::Code& code) override {
        auto func = std::dynamic_pointer_cast<Func>(expr);
        if (func != nullptr) {
            func->captures.ids.erase(binding_id);
            code.scope->add_symbol(
                binding_id, IR::NamedFunc{func, func->captures.to_env(code), code.scope}
            );
            return nullptr;
        }
        llvm::Value* value = expr->codegen(code);
        code.scope->add_symbol(binding_id, value);
        return nullptr;
    };
};

class Program : public Node {
    std::shared_ptr<Expr> expr;
    std::unordered_map<std::string, SEM::BindingId> builtin_ids;
  public:
    Program(Expr* _expr) : expr(_expr) {}
    std::ostream& print(std::ostream& os) const override { return os << *expr; }
    std::pair<SEM::TypePtr, SEM::SubstitPtr> infer_type(SEM::Env &env) override {
        env.new_scope();
        env.add_builtins(builtin_ids);
        auto [type, s1] = expr->infer_type(env);
        env.pop_scope();

        auto s2 = type->unify(std::make_shared<SEM::IntType>());

        inferred_type = std::make_shared<SEM::IntType>();
        s1->compose(s2);

        substitute_hook(s1);
        return std::pair(inferred_type, s1);
    }
    void substitute_hook(SEM::SubstitPtr substit) override { expr->substitute(substit); }
    llvm::Value* codegen(IR::Code& code) override {
        code.generate_builtins(builtin_ids);
        llvm::FunctionType* main_type = llvm::FunctionType::get(code.builder.getInt32Ty(), false);
        llvm::Function* main = llvm::Function::Create(
            main_type, llvm::Function::ExternalLinkage, "main", code.module
        );
        llvm::BasicBlock* entry = llvm::BasicBlock::Create(code.context, "entry", main);
        code.builder.SetInsertPoint(entry);
        llvm::Value* ret = expr->codegen(code);
        code.builder.CreateRet(ret);
        return nullptr;
    }
};
}; // namespace AST
#endif
