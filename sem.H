#ifndef __SEM_H
#define __SEM_H

#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <cstdint>
#include <sstream>


namespace SEM {
class Type;
using TypePtr = std::shared_ptr<Type>;
class VarType;

class Substit;
using SubstitPtr = std::shared_ptr<Substit>;

class Type {
  public:
    virtual ~Type() = default;
    virtual std::ostream& print(std::ostream& os) const = 0;
    friend std::ostream& operator<<(std::ostream& os, const Type& type) { return type.print(os); }
    virtual TypePtr substitute(SubstitPtr substit) { return TypePtr(this); };
    virtual SubstitPtr unify(TypePtr t) = 0;
    virtual bool occurs(uint64_t id) { return false; };
};
class Substit {
  public:
    std::unordered_map<uint64_t, TypePtr> map;
    Substit() {}
    SubstitPtr compose(SubstitPtr s) {
        for (auto& [name, t] : map) {
            map.emplace(name, t->substitute(s));
        }
        for (auto& [name, t] : s->map) {
            map.try_emplace(name, t);
        }
        return SubstitPtr(this);
    }
};

class IntType : public Type {
  public:
    std::ostream& print(std::ostream& os) const override { return os << "IntType"; }
    SubstitPtr unify(TypePtr t) override {
        if (std::dynamic_pointer_cast<VarType>(t) != nullptr) { return t->unify(TypePtr(this)); }
        if (std::dynamic_pointer_cast<IntType>(t) == nullptr) {
            std::ostringstream oss;
            oss << "Cannot unify " << *this << " and " << *t << ".\n";
            throw std::runtime_error(oss.str());
        }
        return nullptr;
    }
};
class BoolType : public Type {
    std::ostream& print(std::ostream& os) const override { return os << "BoolType"; }
    SubstitPtr unify(TypePtr t) override {
        if (std::dynamic_pointer_cast<VarType>(t) != nullptr) { return t->unify(TypePtr(this)); }
        if (std::dynamic_pointer_cast<BoolType>(t) == nullptr) {
            std::ostringstream oss;
            oss << "Cannot unify " << *this << " and " << *t << ".\n";
            throw std::runtime_error(oss.str());
        }
        return nullptr;
    }
};
class UnitType : public Type {
    std::ostream& print(std::ostream& os) const override { return os << "BoolType"; }
    SubstitPtr unify(TypePtr t) override {
        if (std::dynamic_pointer_cast<VarType>(t) != nullptr) { return t->unify(TypePtr(this)); }
        if (std::dynamic_pointer_cast<UnitType>(t) == nullptr) {
            std::ostringstream oss;
            oss << "Cannot unify " << *this << " and " << *t << ".\n";
            throw std::runtime_error(oss.str());
        }
        return nullptr;
    }
};
class VarType : public Type {
    uint64_t id;
  public:
    VarType(uint64_t _id) : id(_id) {}
    static std::shared_ptr<VarType> create() {
        static uint64_t x = 0;
        return std::make_shared<VarType>(x++);
    }
    std::ostream& print(std::ostream& os) const override { return os << "VarType(" << id << ")"; }
    TypePtr substitute(SubstitPtr substit) override {
        if (substit == nullptr || !substit->map.contains(id)) {
            return TypePtr(this);
        }
        return substit->map.at(id);
    }
    SubstitPtr unify(TypePtr t) override {
        std::shared_ptr<VarType> t_var_type = std::dynamic_pointer_cast<VarType>(t);
        if ((t_var_type != nullptr) && (id == t_var_type->id)) {
            return nullptr;
        }
        if (t_var_type->occurs(id)) {
            std::ostringstream oss;
            oss << "Failed occurs check, cannot unify " << *this << " and " << *t << ".\n";
            throw std::runtime_error(oss.str());
        }
        SubstitPtr substit = std::make_shared<Substit>();
        substit->map.emplace(id, t);
        return substit;
    }
    bool occurs(uint64_t id) override { return this->id == id; }
};
class FuncType : public Type {
    TypePtr arg_type;
    TypePtr return_type;
  public:
    FuncType(TypePtr _arg_type, TypePtr _return_type)
        : arg_type(_arg_type), return_type(_return_type) {}
    std::ostream& print(std::ostream& os) const override {
        return os << "FuncType(" << *arg_type << " -> " << *return_type << ")";
    }
    TypePtr substitute(SubstitPtr substit) override {
        if (substit != nullptr) {
            arg_type = arg_type->substitute(substit);
            return_type = return_type->substitute(substit);
        }
        return TypePtr(this);
    }
    SubstitPtr unify(TypePtr t) override {
        if (std::dynamic_pointer_cast<VarType>(t) != nullptr) { return t->unify(TypePtr(this)); }
        std::shared_ptr<FuncType> t_func_type = std::dynamic_pointer_cast<FuncType>(t);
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
};

class TypeScheme {
    TypePtr type;
    std::unordered_set<uint64_t> vars;
  public:
    TypeScheme(TypePtr _type) : type(_type) {};
    TypePtr instantiate() {
        SubstitPtr substit = std::make_shared<Substit>();
        for (uint64_t var : vars) {
            substit->map.emplace(var, VarType::create());
        }
        return type->substitute(substit);
    }
    void substitute(SubstitPtr substit) {
        if (substit == nullptr) { return; }
        SubstitPtr filtered_substit = std::make_shared<Substit>(*substit);
        std::erase_if(filtered_substit->map, [this](const auto& kv){ vars.contains(kv.first); });
        type->substitute(filtered_substit);
    }
};

class Env {
  public:
    std::unordered_map<std::string, std::shared_ptr<TypeScheme>> map;
    Env() {}
    std::shared_ptr<TypeScheme> get(const std::string &name) {
        auto it = map.find(name);
        return (it == map.end()) ? nullptr : it->second;
    }
    void substitute(SubstitPtr substit) {
        if (substit == nullptr) { return; }
        for (auto& [_, scheme] : map) {
            scheme->substitute(substit);
        }
    }
};
}; // namespace SEM
#endif
