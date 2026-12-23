#ifndef __SEM_H
#define __SEM_H

#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <cstdint>
#include <format>
#include <sstream>
#include <string>
#include <array>
#include <vector>
#include <ranges>
#include <iostream>
#include "llvm/IR/Type.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/LLVMContext.h"

namespace IR {
class Code;
}

namespace SEM {
class Type;
using TypePtr = std::shared_ptr<Type>;
class VarType;
class FuncType;
using FuncTypePtr = std::shared_ptr<FuncType>;

class Substit;
using SubstitPtr = std::shared_ptr<Substit>;

class TypeScheme;
using TypeSchemePtr = std::shared_ptr<TypeScheme>;

class Env;
class Scope;
using ScopePtr = std::shared_ptr<Scope>;

class Type : public std::enable_shared_from_this<Type> {
  public:
    virtual ~Type() = default;
    virtual std::ostream& print(std::ostream& os) const = 0;
    friend std::ostream& operator<<(std::ostream& os, const Type& type) { return type.print(os); }
    virtual TypePtr substitute(SubstitPtr substit) { return shared_from_this(); };
    virtual SubstitPtr unify(TypePtr t) = 0;
    virtual bool occurs(uint64_t id) { return false; };
    virtual std::unordered_set<uint64_t> free_vars() { return {}; }
    TypeSchemePtr generalize(Env& env);
    virtual llvm::Type* llvm_type(llvm::LLVMContext& conext) = 0;
};
class Substit : public std::enable_shared_from_this<Substit> {
  public:
    std::unordered_map<uint64_t, TypePtr> map;
    Substit() {}
    SubstitPtr compose(SubstitPtr s) {
        for (auto& [_, t] : map) {
            t = t->substitute(s);
        }
        for (auto& [name, t] : s->map) {
            map.try_emplace(name, t);
        }
        return shared_from_this();
    }
};

class IntType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "IntType"; }
    SubstitPtr unify(TypePtr t) override {
        if (std::dynamic_pointer_cast<VarType>(t) != nullptr) {
            return t->unify(shared_from_this());
        }
        if (std::dynamic_pointer_cast<IntType>(t) == nullptr) {
            std::ostringstream oss;
            oss << "Cannot unify " << *this << " and " << *t << ".\n";
            throw std::runtime_error(oss.str());
        }
        return std::make_shared<Substit>();
    }
    llvm::Type* llvm_type(llvm::LLVMContext& context) override {
        return llvm::Type::getInt32Ty(context);
    }
};
class BoolType : public Type {
    std::ostream& print(std::ostream& os) const override { return os << "BoolType"; }
    SubstitPtr unify(TypePtr t) override {
        if (std::dynamic_pointer_cast<VarType>(t) != nullptr) {
            return t->unify(shared_from_this());
        }
        if (std::dynamic_pointer_cast<BoolType>(t) == nullptr) {
            std::ostringstream oss;
            oss << "Cannot unify " << *this << " and " << *t << ".\n";
            throw std::runtime_error(oss.str());
        }
        return std::make_shared<Substit>();
    }
    llvm::Type* llvm_type(llvm::LLVMContext& context) override {
        return llvm::Type::getInt1Ty(context);
    }
};
class UnitType : public Type {
    std::ostream& print(std::ostream& os) const override { return os << "UnitType"; }
    SubstitPtr unify(TypePtr t) override {
        if (std::dynamic_pointer_cast<VarType>(t) != nullptr) {
            return t->unify(shared_from_this());
        }
        if (std::dynamic_pointer_cast<UnitType>(t) == nullptr) {
            std::ostringstream oss;
            oss << "Cannot unify " << *this << " and " << *t << ".\n";
            throw std::runtime_error(oss.str());
        }
        return std::make_shared<Substit>();
    }
    llvm::Type* llvm_type(llvm::LLVMContext& context) override {
        return llvm::Type::getInt1Ty(context);
    }
};
class VarType : public Type {
  public:
    uint64_t id;
    VarType(uint64_t _id) : id(_id) {}
    static std::shared_ptr<VarType> create() {
        static uint64_t x = 0;
        return std::make_shared<VarType>(x++);
    }
    std::ostream& print(std::ostream& os) const override { return os << "VarType(" << id << ")"; }
    TypePtr substitute(SubstitPtr substit) override {
        auto it = substit->map.find(id);
        return (it == substit->map.end()) ? shared_from_this() : it->second;
    }
    SubstitPtr unify(TypePtr t) override {
        std::shared_ptr<VarType> t_var_type = std::dynamic_pointer_cast<VarType>(t);
        if ((t_var_type != nullptr) && (id == t_var_type->id)) {
            return std::make_shared<Substit>();
        }
        if (t->occurs(id)) {
            std::ostringstream oss;
            oss << "Failed occurs check, cannot unify " << *this << " and " << *t << ".\n";
            throw std::runtime_error(oss.str());
        }
        SubstitPtr substit = std::make_shared<Substit>();
        substit->map.emplace(id, t);
        return substit;
    }
    bool occurs(uint64_t id) override { return this->id == id; }
    std::unordered_set<uint64_t> free_vars() override { return {id}; }
    llvm::Type* llvm_type(llvm::LLVMContext& context) override {
        throw std::runtime_error("Unresolved variable type has no llvm type.");
    }
};
class FuncType : public Type {
  public:
    TypePtr arg_type;
    TypePtr return_type;
    FuncType(TypePtr _arg_type, TypePtr _return_type)
        : arg_type(_arg_type), return_type(_return_type) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "FuncType(" << *arg_type << " -> " << *return_type << ")";
    }
    TypePtr substitute(SubstitPtr substit) override {
        return std::make_shared<FuncType>(
            arg_type->substitute(substit), return_type->substitute(substit)
        );
    }
    SubstitPtr unify(TypePtr t) override {
        if (std::dynamic_pointer_cast<VarType>(t) != nullptr) {
            return t->unify(shared_from_this());
        }
        FuncTypePtr t_func_type = std::dynamic_pointer_cast<FuncType>(t);
        if (t_func_type == nullptr) {
            std::ostringstream oss;
            oss << "Cannot unify " << *this << " and " << *t << ".\n";
            throw std::runtime_error(oss.str());
        }
        SubstitPtr s1 = arg_type->unify(t_func_type->arg_type);
        SubstitPtr s2 = (return_type->substitute(s1))->unify(
            (t_func_type->return_type)->substitute(s1)
        );
        return s1->compose(s2);
    }
    bool occurs(uint64_t id) override { return arg_type->occurs(id) || return_type->occurs(id); }
    std::unordered_set<uint64_t> free_vars() override {
        auto fv1 = arg_type->free_vars();
        fv1.merge(return_type->free_vars());
        return fv1;
    }
    llvm::Type* llvm_type(llvm::LLVMContext& context) override {
        auto ptr = llvm::PointerType::get(context, 0);
        return llvm::StructType::get(context, {ptr, ptr});
    }
    llvm::FunctionType* llvm_signature(llvm::LLVMContext& context) {
        return llvm::FunctionType::get(
            return_type->llvm_type(context),
            {llvm::PointerType::get(context, 0), arg_type->llvm_type(context)}, false
        );
    }
};

class TypeScheme {
    std::unordered_set<uint64_t> vars;
  public:
    TypePtr type;
    TypeScheme(TypePtr _type) : type(_type) {};
    TypeScheme(TypePtr _type, std::unordered_set<uint64_t> _vars) : type(_type), vars(_vars) {};
    TypePtr instantiate() {
        SubstitPtr substit = std::make_shared<Substit>();
        for (uint64_t var : vars) {
            substit->map.emplace(var, VarType::create());
        }
        return type->substitute(substit);
    }
    void substitute(SubstitPtr substit) {
        SubstitPtr filtered_substit = std::make_shared<Substit>(*substit);
        std::erase_if(filtered_substit->map, [this](const auto& kv){
            return vars.contains(kv.first);
        });
        type = type->substitute(filtered_substit);
    }
    std::unordered_set<uint64_t> free_vars() {
        std::unordered_set<uint64_t> fv = type->free_vars();
        for (uint64_t v : vars) {
            fv.erase(v);
        }
        return fv;
    }
};

struct Captures {
    std::unordered_set<std::string> names;
    llvm::StructType* get_env_type(IR::Code& code);
    llvm::Value* to_env(IR::Code& code);
    void unpack_env(llvm::Value* env, IR::Code& code);
};

class Scope {
  public:
    std::unordered_map<std::string, TypeSchemePtr> map;
    Captures* captures;
    Scope(Captures* _captures = nullptr) : captures(_captures) {}
    TypeSchemePtr get(const std::string &name) const {
        auto it = map.find(name);
        return (it == map.end()) ? nullptr : it->second;
    }
    void substitute(SubstitPtr substit) {
        for (auto& [_, scheme] : map) {
            scheme->substitute(substit);
        }
    }
    std::unordered_set<uint64_t> free_vars() const {
        std::unordered_set<uint64_t> fv;
        for (auto& [_, scheme] : map) {
            fv.merge(scheme->free_vars());
        }
        return fv;
    }
    void add_builtin_functions() {
        constexpr std::array<std::string_view, 4> arith_ops = {
            "moo.add", "moo.sub", "moo.mul", "moo.div"
        };
        for (std::string_view op : arith_ops) {
            auto type = std::make_shared<SEM::FuncType>(
                std::make_shared<SEM::IntType>(),
                std::make_shared<SEM::FuncType>(
                    std::make_shared<SEM::IntType>(), std::make_shared<SEM::IntType>()
                )
            );
            map.emplace(op, std::make_shared<SEM::TypeScheme>(type));
        }

        // TODO: eq and neq on bools too.
        // constexpr std::array<std::string_view, 2> eq_ops = {"moo.eq", "moo.neq"};
        // for (std::string_view op : eq_ops) {
        //     auto var = SEM::VarType::create();
        //     auto type = std::make_shared<SEM::FuncType>(
        //         var, std::make_shared<SEM::FuncType>(var, std::make_shared<SEM::BoolType>())
        //     );
        //     auto vars = std::unordered_set<uint64_t>{var->id};
        //     map.emplace(op, std::make_shared<SEM::TypeScheme>(type, vars));
        // }
        constexpr std::array<std::string_view, 6> arith_cmp_ops = {
            "moo.eq", "moo.neq", "moo.lt", "moo.gt", "moo.lte", "moo.gte"
        };
        for (std::string_view op : arith_cmp_ops) {
            auto type = std::make_shared<SEM::FuncType>(
                std::make_shared<SEM::IntType>(),
                std::make_shared<SEM::FuncType>(
                    std::make_shared<SEM::IntType>(),
                    std::make_shared<SEM::BoolType>()
                )
            );
            map.emplace(op, std::make_shared<SEM::TypeScheme>(type));
        }

        auto not_type = std::make_shared<SEM::FuncType>(
            std::make_shared<SEM::BoolType>(), std::make_shared<SEM::BoolType>()
        );
        map.emplace("moo.not", std::make_shared<SEM::TypeScheme>(not_type));

        auto print_int_type = std::make_shared<SEM::FuncType>(
            std::make_shared<SEM::IntType>(), std::make_shared<SEM::UnitType>()
        );
        map.emplace("print_int", std::make_shared<TypeScheme>(print_int_type));
    }
};

const std::unordered_set<std::string> builtin_names{
    "moo.add", "moo.sub", "moo.mul", "moo.div",
    "moo.eq", "moo.neq", "moo.lt", "moo.gt", "moo.lte", "moo.gte",
    "moo.not", "print_int"
};
class Env {
    std::vector<ScopePtr> scopes;
  public:
    Env() {}
    void pop_scope() { scopes.pop_back(); }
    void new_scope(Captures* captures = nullptr) {
        scopes.emplace_back(std::make_shared<Scope>(captures));
    }
    TypeSchemePtr get(const std::string& name, bool rec, bool capture) {
        if (!rec) { return scopes.back()->get(name); }
        for (const ScopePtr scope : std::views::reverse(scopes)) {
            auto scheme = scope->get(name);
            if (scheme != nullptr) {
                if (capture && !builtin_names.contains(name)) {
                    for (const ScopePtr scopej : std::views::reverse(scopes)) {
                        if (scope == scopej) { break; }
                        if (scopej->captures != nullptr) { scopej->captures->names.emplace(name);  }
                    }
                }
                return scheme;
            }
        }
        return nullptr;
    }
    void add(const std::string& name, TypeSchemePtr type_scheme) {
        bool inserted = scopes.back()->map.emplace(name, type_scheme).second;
        if (!inserted) {
            throw std::runtime_error(std::format("'{}' is already defined in this scope", name));
        }
    }
    void substitute(SubstitPtr substit) {
        for (ScopePtr scope : scopes) {
            scope->substitute(substit);
        }
    }
    std::unordered_set<uint64_t> free_vars() {
        std::unordered_set<uint64_t> fv;
        for (const ScopePtr scope : scopes) {
            fv.merge(scope->free_vars());
        }
        return fv;
    }
    void add_builtin_functions() {
        if (scopes.size() != 1) {
            std::ostringstream oss;
            oss << "Only add builtins to global scope. Found " << scopes.size() << " scopes.";
            throw std::runtime_error(oss.str());
        }
        scopes[0]->add_builtin_functions();
    }
};

inline TypeSchemePtr Type::generalize(Env& env) {
    std::unordered_set<uint64_t> fv = free_vars();
    for (uint64_t var : env.free_vars()) {
        fv.erase(var);
    }
    return std::make_shared<TypeScheme>(shared_from_this(), std::move(fv));
}
}; // namespace SEM
#endif
