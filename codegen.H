#ifndef __CODEGEN_H
#define __CODEGEN_H

#include <memory>
#include <unordered_map>
#include <string>
#include <format>
#include <variant>
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Module.h"
#include "sem.H"


namespace AST {
class Func;
using FuncPtr = std::shared_ptr<Func>;
};

namespace IR {
class Scope;
using ScopePtr = std::shared_ptr<Scope>;

class Code;

struct NamedFunc {
    AST::FuncPtr func;
    llvm::Value* env;
    std::weak_ptr<Scope> decl_scope;
    NamedFunc(AST::FuncPtr _func, llvm::Value* _env, std::weak_ptr<Scope> _decl_scope) :
        func(_func), env(_env), decl_scope(_decl_scope) {}
};
using Symbol = std::variant<llvm::Value*, NamedFunc>;
inline llvm::Value* get_symbol_llvm_value(Symbol symbol) {
    if (std::holds_alternative<llvm::Value*>(symbol)) {
        return std::get<llvm::Value*>(symbol);
    }
    return std::get<NamedFunc>(symbol).env;
}

class Scope : public std::enable_shared_from_this<Scope> {
    inline static int next_id = 0;
    std::unordered_map<std::string, Symbol> symbols;
  public:
    int id;
    ScopePtr prev;
    Scope(ScopePtr _prev) : id(next_id++), prev(_prev) {}
    Symbol get(const std::string& name) {
        auto it = symbols.find(name);
        if (it != symbols.end()) { return it->second; }

        if (prev != nullptr) { return prev->get(name); }
        throw std::runtime_error(std::format("'{}' is undefined.", name));
    }
    void add(const std::string& name, Symbol value) {
        bool inserted = symbols.emplace(name, value).second;
        if (!inserted) {
            throw std::runtime_error(std::format("'{}' is already defined in this scope", name));
        }
    }
};

class Code {
  public:
    llvm::LLVMContext context;
    llvm::Module module;
    llvm::IRBuilder<> builder;
    ScopePtr scope = std::make_shared<Scope>(nullptr);
    SEM::SubstitPtr substit = std::make_shared<SEM::Substit>();
    Code() : context(), module("moo", context), builder(context) {}
    void new_scope() { scope = std::make_shared<Scope>(scope); }
    void pop_scope() { scope = scope->prev; }
    SEM::TypePtr resolve_type(SEM::TypePtr type) { return type->substitute(substit); }
    llvm::Value* make_closure(llvm::Function* func, llvm::Value* env = nullptr) {
        if (env == nullptr) {
            env = llvm::ConstantPointerNull::get(llvm::PointerType::get(context, 0));
        }
        auto ptr = llvm::PointerType::get(context, 0);
        auto closure_struct = llvm::StructType::get(context, {ptr, ptr});
        llvm::Value* closure = llvm::PoisonValue::get(closure_struct);
        closure = builder.CreateInsertValue(closure, env, {0}, "with_env");
        return builder.CreateInsertValue(closure, func, {1}, "with_func");
    }
    void generate_builtins() {
        // moo.not.
        auto not_type = llvm::FunctionType::get(
            builder.getInt1Ty(), {builder.getPtrTy(0), builder.getInt1Ty()}, false
        );
        llvm::Function* not_func = llvm::Function::Create(
            not_type, llvm::Function::ExternalLinkage, "moo.not", module
        );
        builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", not_func));
        builder.CreateRet(builder.CreateNot(not_func->getArg(1), "t"));
        scope->add("moo.not", make_closure(not_func));

        // print_int.
        llvm::FunctionCallee printf_func = module.getOrInsertFunction(
            "printf", llvm::FunctionType::get(builder.getInt32Ty(), {builder.getPtrTy(0)}, true)
        );
        auto print_int_type = llvm::FunctionType::get(
            builder.getInt1Ty(), {builder.getPtrTy(0), builder.getInt32Ty()}, false
        );
        llvm::Function* print_int_func = llvm::Function::Create(
            print_int_type, llvm::Function::ExternalLinkage, "print_int", module
        );
        builder.SetInsertPoint(llvm::BasicBlock::Create(context,"entry", print_int_func));
        llvm::Value* int_fmt = builder.CreateGlobalString("%d\n", "int_fmt");
        builder.CreateCall(printf_func, {int_fmt, print_int_func->getArg(1)}, "t");
        builder.CreateRet(builder.getFalse());
        scope->add("print_int", make_closure(print_int_func));

        // llvm::Function* add_func = llvm::Function::Create(
        //     llvm::FunctionType::get(builder.getPtrTy(0), {builder.getInt32Ty()}, false),
        //     llvm::Function::ExternalLinkage, "moo.add", module
        // );
        // builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", not_func));
        // builder.CreateRet(builder.CreateNot(not_func->getArg(0), "t"));
        // scope->add("moo.add", add_func);
    }
};
}; // namespace IR

inline llvm::StructType* SEM::Captures::get_env_type(IR::Code& code) {
    std::vector<llvm::Type*> capture_types;
    for (const auto& name : names) {
        capture_types.emplace_back(get_symbol_llvm_value(code.scope->get(name))->getType());
    }
    return llvm::StructType::get(code.context, capture_types);
}
inline llvm::Value* SEM::Captures::to_env(IR::Code& code) {
    if (names.empty()) {
        return llvm::ConstantPointerNull::get(llvm::PointerType::get(code.context, 0));
    }

    llvm::FunctionType* malloc_type = llvm::FunctionType::get(
        llvm::PointerType::getUnqual(code.context), {code.builder.getInt64Ty()}, false
    );
    auto malloc_func = code.module.getOrInsertFunction("malloc", malloc_type);

    llvm::StructType* env_type = get_env_type(code);
    uint64_t env_size = code.module.getDataLayout().getTypeAllocSize(env_type);
    auto env = code.builder.CreateCall(malloc_func, {code.builder.getInt64(env_size)}, "env");

    int i = 0;
    for (const auto& name : names) {
        llvm::Value* ptr = code.builder.CreateStructGEP(env_type, env, i++, "env_arg");
        auto* value = get_symbol_llvm_value(code.scope->get(name));
        code.builder.CreateStore(value, ptr);
    }
    return env;
}
inline void SEM::Captures::unpack_env(llvm::Value* env, IR::Code& code) {
    llvm::StructType* env_type = get_env_type(code);
    int i = 0;
    for (const auto& name : names) {
        llvm::Value* ptr = code.builder.CreateStructGEP(env_type, env, i);
        llvm::Value* value = code.builder.CreateLoad(env_type->getElementType(i++), ptr, name);

        auto symbol = code.scope->get(name);
        if (std::holds_alternative<llvm::Value*>(symbol)) {
            code.scope->add(name, value);
            continue;
        }
        auto named_func = std::get<IR::NamedFunc>(symbol);
        named_func.env = value;
        code.scope->add(name, named_func);
    }
}
#endif
