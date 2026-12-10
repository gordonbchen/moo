#ifndef __CODEGEN_H
#define __CODEGEN_H

#include <unordered_map>
#include <string>
#include <format>
#include <vector>
#include <ranges>
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Module.h"

namespace IR {
class Scopes {
  public:
    std::vector<std::unordered_map<std::string, llvm::Value*>> scopes;
    Scopes() { scopes.emplace_back(); }
    void pop_scope() { scopes.pop_back(); }
    void new_scope() { scopes.emplace_back(); }
    llvm::Value* get(const std::string& name) {
        for (const auto& scope : std::views::reverse(scopes)) {
            auto it = scope.find(name);
            if (it != scope.end()) {return it->second; }
        }
        return nullptr;
    }
    void add(const std::string& name, llvm::Value* value) {
        bool inserted = scopes.back().emplace(name, value).second;
        if (!inserted) {
            throw std::runtime_error(std::format("'{}' is already defined in this scope", name));
        }
    }
};

class Code{
  public:
    Scopes scopes;
    llvm::LLVMContext context;
    llvm::Module module;
    llvm::IRBuilder<> builder;
    Code() : scopes(), context(), module("moo", context), builder(context) {}
};
};
#endif
