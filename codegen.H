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

using Symbol = std::variant<llvm::Value*, AST::FuncPtr>;
struct ResolvedSymbol {
    Symbol symbol;
    ScopePtr declaring_scope;
};

class Scope : public std::enable_shared_from_this<Scope> {
    inline static int next_id = 0;
    int id;
    std::unordered_map<std::string, Symbol> symbols;
  public:
    ScopePtr prev;
    Scope(ScopePtr _prev) : id(next_id++), prev(_prev) {}
    ResolvedSymbol get(const std::string& name) {
        auto it = symbols.find(name);
        if (it != symbols.end()) { return {it->second, shared_from_this()}; }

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
    void generate_builtins() {
        auto not_type = llvm::FunctionType::get(
            builder.getInt1Ty(), {builder.getPtrTy(0), builder.getInt1Ty()}, false
        );
        llvm::Function* not_func = llvm::Function::Create(
            not_type, llvm::Function::ExternalLinkage, "moo.not", module
        );
        builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", not_func));
        builder.CreateRet(builder.CreateNot(not_func->getArg(1), "t"));
        scope->add("moo.not", not_func);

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
        scope->add("print_int", print_int_func);

        // llvm::Function* add_func = llvm::Function::Create(
        //     llvm::FunctionType::get(builder.getPtrTy(0), {builder.getInt32Ty()}, false),
        //     llvm::Function::ExternalLinkage, "moo.add", module
        // );
        // builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", not_func));
        // builder.CreateRet(builder.CreateNot(not_func->getArg(0), "t"));
        // scope->add("moo.add", add_func);
    }
};
};
#endif
