#include <iostream>
#include "llvm/IR/Verifier.h"
#include "llvm/Support/raw_ostream.h"
#include "ast.H"
#include "parser.H"


int main(int argc, char *argv[]) try {
    if (argc > 2) {
        std::cerr << "Usage: " << argv[0] << " [FILENAME]\n";
        return 1;
    }

    Parser parser;
    auto root = parser.run(argc == 2 ? argv[1] : nullptr);
    if (root == nullptr) { return 1; }
    std::cerr << *root << '\n';

    SEM::Env env;
    root->infer_type(env);

    IR::Code code;
    root->codegen(code);

    code.module.print(llvm::outs(), nullptr);
    return llvm::verifyModule(code.module, &llvm::errs());
}
catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
