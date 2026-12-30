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
    inline static uint64_t next_scope_id = 0;
    std::unordered_map<int64_t, Symbol> ids_to_symbols;
  public:
    uint64_t scope_id;
    ScopePtr prev;
    Scope(ScopePtr _prev) : scope_id(next_scope_id++), prev(_prev) {}
    Symbol get_symbol(int64_t id) {
        auto it = ids_to_symbols.find(id);
        if (it != ids_to_symbols.end()) { return it->second; }

        if (prev != nullptr) { return prev->get_symbol(id); }
        throw std::runtime_error(std::format("Symbol '{}' is undefined.", id));
    }
    void add_symbol(int64_t id, Symbol value) {
        bool inserted = ids_to_symbols.emplace(id, value).second;
        if (!inserted) {
            throw std::runtime_error(std::format("'{}' is already defined in this scope", id));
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
    llvm::Value* generate_malloc(llvm::StructType* struct_type) {
        llvm::FunctionType* malloc_type = llvm::FunctionType::get(
            llvm::PointerType::getUnqual(context), {builder.getInt64Ty()}, false
        );
        auto malloc_func = module.getOrInsertFunction("malloc", malloc_type);

        uint64_t struct_size = module.getDataLayout().getTypeAllocSize(struct_type);
        return builder.CreateCall(malloc_func, {builder.getInt64(struct_size)}, "struct");
    }
    void generate_builtins(std::unordered_map<std::string, int64_t> builtin_ids) {
        // moo.not.
        auto not_type = llvm::FunctionType::get(
            builder.getInt1Ty(), {builder.getPtrTy(0), builder.getInt1Ty()}, false
        );
        llvm::Function* not_func = llvm::Function::Create(
            not_type, llvm::Function::ExternalLinkage, "moo.not", module
        );
        builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", not_func));
        builder.CreateRet(builder.CreateNot(not_func->getArg(1), "t"));
        scope->add_symbol(builtin_ids.at("moo.not"), make_closure(not_func));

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
        scope->add_symbol(builtin_ids.at("print_int"), make_closure(print_int_func));

        generate_binary_builtin(
            "moo.add", builder.getInt32Ty(),
            [&](auto x, auto y) { return builder.CreateAdd(x, y, "t"); },
            builtin_ids
        );
        generate_binary_builtin(
            "moo.sub", builder.getInt32Ty(),
            [&](auto x, auto y) { return builder.CreateSub(x, y, "t"); },
            builtin_ids
        );
        generate_binary_builtin(
            "moo.mul", builder.getInt32Ty(),
            [&](auto x, auto y) { return builder.CreateMul(x, y, "t"); },
            builtin_ids
        );
        generate_binary_builtin(
            "moo.div", builder.getInt32Ty(),
            [&](auto x, auto y) { return builder.CreateSDiv(x, y, "t"); },
            builtin_ids
        );

        generate_binary_builtin(
            "moo.eq", builder.getInt1Ty(),
            [&](auto x, auto y) { return builder.CreateICmpEQ(x, y, "t"); },
            builtin_ids
        );
        generate_binary_builtin(
            "moo.neq", builder.getInt1Ty(),
            [&](auto x, auto y) { return builder.CreateICmpNE(x, y, "t"); },
            builtin_ids
        );

        generate_binary_builtin(
            "moo.lt", builder.getInt1Ty(),
            [&](auto x, auto y) { return builder.CreateICmpSLT(x, y, "t"); },
            builtin_ids
        );
        generate_binary_builtin(
            "moo.lte", builder.getInt1Ty(),
            [&](auto x, auto y) { return builder.CreateICmpSLE(x, y, "t"); },
            builtin_ids
        );
        generate_binary_builtin(
            "moo.gt", builder.getInt1Ty(),
            [&](auto x, auto y) { return builder.CreateICmpSGT(x, y, "t"); },
            builtin_ids
        );
        generate_binary_builtin(
            "moo.gte", builder.getInt1Ty(),
            [&](auto x, auto y) { return builder.CreateICmpSGE(x, y, "t"); },
            builtin_ids
        );
    }
    void generate_binary_builtin(
        const std::string& name, llvm::Type* ret_type, auto op,
        std::unordered_map<std::string, int64_t> builtin_ids
    ) {
        auto inner_type = llvm::FunctionType::get(
            ret_type, {builder.getPtrTy(0), builder.getInt32Ty()}, false
        );
        auto inner_func = llvm::Function::Create(
            inner_type, llvm::Function::ExternalLinkage, std::format("{}.inner", name), module
        );
        builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", inner_func));
        auto x = builder.CreateLoad(builder.getInt32Ty(), inner_func->getArg(0), "x");
        builder.CreateRet(op(x, inner_func->getArg(1)));

        auto outer_type = llvm::FunctionType::get(
            llvm::StructType::get(context, {builder.getPtrTy(0), builder.getPtrTy(0)}, false),
            {builder.getPtrTy(0), builder.getInt32Ty()}, false
        );
        auto outer_func = llvm::Function::Create(
            outer_type, llvm::Function::ExternalLinkage, name, module
        );
        builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", outer_func));
        auto env = generate_malloc(llvm::StructType::get(context, {builder.getInt32Ty()}, false));
        builder.CreateStore(outer_func->getArg(1), env);
        builder.CreateRet(make_closure(inner_func, env));
        scope->add_symbol(builtin_ids.at(name), make_closure(outer_func));
    }
};
}; // namespace IR

inline llvm::StructType* SEM::Captures::get_env_type(IR::Code& code) {
    std::vector<llvm::Type*> capture_types;
    for (const auto& id : ids) {
        capture_types.emplace_back(get_symbol_llvm_value(code.scope->get_symbol(id))->getType());
    }
    return llvm::StructType::get(code.context, capture_types);
}
inline llvm::Value* SEM::Captures::to_env(IR::Code& code) {
    if (ids.empty()) {
        return llvm::ConstantPointerNull::get(llvm::PointerType::get(code.context, 0));
    }

    llvm::StructType* env_type = get_env_type(code);
    auto env = code.generate_malloc(env_type);

    int i = 0;
    for (const auto& id : ids) {
        llvm::Value* ptr = code.builder.CreateStructGEP(env_type, env, i++, "env_arg");
        auto* value = get_symbol_llvm_value(code.scope->get_symbol(id));
        code.builder.CreateStore(value, ptr);
    }
    return env;
}
inline void SEM::Captures::unpack_env(llvm::Value* env, IR::Code& code) {
    llvm::StructType* env_type = get_env_type(code);
    int i = 0;
    for (const auto& id : ids) {
        llvm::Value* ptr = code.builder.CreateStructGEP(env_type, env, i);
        llvm::Value* value = code.builder.CreateLoad(env_type->getElementType(i++), ptr, id);

        auto symbol = code.scope->get_symbol(id);
        if (std::holds_alternative<llvm::Value*>(symbol)) {
            code.scope->add_symbol(id, value);
            continue;
        }
        auto named_func = std::get<IR::NamedFunc>(symbol);
        named_func.env = value;
        code.scope->add_symbol(id, named_func);
    }
}
#endif
