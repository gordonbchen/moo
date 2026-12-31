#ifndef __CODEGEN_H
#define __CODEGEN_H

#include <llvm/IR/DerivedTypes.h>
#include <memory>
#include <unordered_map>
#include <string>
#include <format>
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Module.h"
#include "sem.H"


namespace IR {
class Scope;
using ScopePtr = std::shared_ptr<Scope>;

class Scope {
    std::unordered_map<SEM::BindingId, llvm::Value*> values;
  public:
    ScopePtr prev;
    Scope(ScopePtr _prev) : prev(_prev) {}
    llvm::Value* get_value(SEM::BindingId id) {
        auto it = values.find(id);
        if (it != values.end()) { return it->second; }

        if (prev != nullptr) { return prev->get_value(id); }
        throw std::runtime_error(std::format("'{}' is undefined.", id));
    }
    void add_value(SEM::BindingId id, llvm::Value* value) {
        bool inserted = values.emplace(id, value).second;
        if (!inserted) {
            throw std::runtime_error(std::format("'{}' is already defined in this scope", id));
        }
    }
};

struct LLVMTypes {
    llvm::Type* bool_;
    llvm::Type* int32;
    llvm::Type* int64;
    llvm::Type* ptr;
    llvm::FunctionType* func;
    llvm::StructType* closure;
    LLVMTypes(llvm::LLVMContext& context) :
        bool_(llvm::Type::getInt1Ty(context)),
        int32(llvm::Type::getInt32Ty(context)),
        int64(llvm::Type::getInt64Ty(context)),
        ptr(llvm::PointerType::get(context, 0)),
        func(llvm::FunctionType::get(ptr, {ptr, ptr}, false)),
        closure(llvm::StructType::get(context, {ptr, ptr})) {}
};

class Code {
  public:
    llvm::LLVMContext context;
    llvm::Module module;
    llvm::IRBuilder<> builder;
    ScopePtr scope = std::make_shared<Scope>(nullptr);
    LLVMTypes types;
    Code() : context(), module("moo", context), builder(context), types(context) {}
    void new_scope() { scope = std::make_shared<Scope>(scope); }
    void pop_scope() { scope = scope->prev; }
    llvm::Value* generate_malloc(llvm::Type* type) {
        llvm::FunctionType* malloc_type = llvm::FunctionType::get(types.ptr, {types.int64}, false);
        auto malloc_func = module.getOrInsertFunction("malloc", malloc_type);
        uint64_t n_bytes = module.getDataLayout().getTypeAllocSize(type);
        return builder.CreateCall(malloc_func, {builder.getInt64(n_bytes)});
    }
    llvm::Value* wrap_value(llvm::Value* value) {
        auto wrapped = generate_malloc(value->getType());
        builder.CreateStore(value, wrapped);
        return wrapped;
    }
    llvm::Value* make_closure(llvm::Function* func, llvm::Value* env) {
        if (env == nullptr) {
            // Constant closures (builtins) are global.
            auto closure = llvm::ConstantStruct::get(
                types.closure, {llvm::ConstantPointerNull::get(types.ptr), func}
            );
            return new llvm::GlobalVariable(
                module, types.closure, true, llvm::GlobalValue::PrivateLinkage,
                closure, func->getName() + ".closure"
            );
        }
        llvm::Value* closure = llvm::PoisonValue::get(types.closure);
        closure = builder.CreateInsertValue(closure, env, {0});
        return wrap_value(builder.CreateInsertValue(closure, func, {1}, "closure"));
    }
    llvm::Function* declare_func(const std::string& name) {
        return llvm::Function::Create(types.func, llvm::Function::InternalLinkage, name, module);
    }
    void generate_builtins(const std::unordered_map<std::string, SEM::BindingId>& builtin_ids) {
        auto printf_func = module.getOrInsertFunction(
            "printf", llvm::FunctionType::get(types.int32, {types.ptr}, true)
        );
        auto print_int_func = declare_func("print_int");
        builder.SetInsertPoint(llvm::BasicBlock::Create(context,"entry", print_int_func));
        llvm::Value* int_fmt = builder.CreateGlobalString("%d\n", "int_fmt");
        llvm::Value* y = builder.CreateLoad(types.int32, print_int_func->getArg(1));
        builder.CreateCall(printf_func, {int_fmt, y});
        builder.CreateRet(wrap_value(builder.getFalse()));
        scope->add_value(builtin_ids.at("print_int"), make_closure(print_int_func, nullptr));

        auto not_func = declare_func("moo.not");
        builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", not_func));
        llvm::Value* x = builder.CreateLoad(types.bool_, not_func->getArg(1));
        builder.CreateRet(wrap_value(builder.CreateNot(x)));
        scope->add_value(builtin_ids.at("moo.not"), make_closure(not_func, nullptr));

        generate_binary_builtin(builtin_ids, "moo.add",
                                [&](auto x, auto y) { return builder.CreateAdd(x, y); });
        generate_binary_builtin(builtin_ids, "moo.sub",
                                [&](auto x, auto y) { return builder.CreateSub(x, y); });
        generate_binary_builtin(builtin_ids, "moo.mul",
                                [&](auto x, auto y) { return builder.CreateMul(x, y); });
        generate_binary_builtin(builtin_ids, "moo.div",
                                [&](auto x, auto y) { return builder.CreateSDiv(x, y); });

        generate_binary_builtin(builtin_ids, "moo.eq", 
                                [&](auto x, auto y) { return builder.CreateICmpEQ(x, y); });
        generate_binary_builtin(builtin_ids, "moo.neq",
                                [&](auto x, auto y) { return builder.CreateICmpNE(x, y); });

        generate_binary_builtin(builtin_ids, "moo.lt", 
                                [&](auto x, auto y) { return builder.CreateICmpSLT(x, y); });
        generate_binary_builtin(builtin_ids, "moo.lte",
                                [&](auto x, auto y) { return builder.CreateICmpSLE(x, y); });
        generate_binary_builtin(builtin_ids, "moo.gt",
                                [&](auto x, auto y) { return builder.CreateICmpSGT(x, y); });
        generate_binary_builtin(builtin_ids, "moo.gte",
                                [&](auto x, auto y) { return builder.CreateICmpSGE(x, y); });
    }
    void generate_binary_builtin(
        const std::unordered_map<std::string, SEM::BindingId>& builtin_ids,
        const std::string& name, auto op
    ) {
        auto inner_func = declare_func(std::format("{}.inner", name));
        builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", inner_func));
        auto x = builder.CreateLoad(types.int32, inner_func->getArg(0));
        auto y = builder.CreateLoad(types.int32, inner_func->getArg(1));
        builder.CreateRet(wrap_value(op(x, y)));

        auto outer_func = declare_func(name);
        builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", outer_func));
        builder.CreateRet(make_closure(inner_func, outer_func->getArg(1)));
        scope->add_value(builtin_ids.at(name), make_closure(outer_func, nullptr));
    }
};
}; // namespace IR

inline llvm::Value* SEM::Captures::to_env(IR::Code& code) {
    if (ids.empty()) { return llvm::ConstantPointerNull::get(code.types.ptr); }
    auto env_type = llvm::ArrayType::get(code.types.ptr, ids.size());
    auto env = code.generate_malloc(env_type);

    int i = 0;
    for (const auto& id : ids) {
        auto idx = code.builder.getInt32(i++);
        llvm::Value* ptr = code.builder.CreateInBoundsGEP(code.types.ptr, env, idx);
        code.builder.CreateStore(code.scope->get_value(id), ptr);
    }
    return env;
}
inline void SEM::Captures::unpack_env(llvm::Value* env, IR::Code& code) {
    int i = 0;
    for (const auto& id : ids) {
        auto idx = code.builder.getInt32(i++);
        llvm::Value* ptr = code.builder.CreateInBoundsGEP(code.types.ptr, env, idx);
        llvm::Value* boxed_val = code.builder.CreateLoad(code.types.ptr, ptr);
        code.scope->add_value(id, boxed_val);
    }
}
#endif
