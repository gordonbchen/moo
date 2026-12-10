/**
 * @file main.cpp
 * @brief Entry point for the compiler driver program.
 *
 * Coordinates parsing, semantic analysis, and code generation phases.
 */
#include <iostream>
#include "parser.H"

/**
 * @brief Main execution function.
 *
 * Takes an optional file path argument, initializes the parser, generates
 * the AST, performs semantic checks, and emits target intermediate code.
 *
 * @param argc The number of command-line arguments.
 * @param argv Vector of command-line argument strings.
 * @return int 0 on success, or non-zero error code thrown during compilation.
 */
int main(int argc, char *argv[]) {
    const char *fn = 0;

    // Extract input filename if provided
    if (argc == 2)
        fn = argv[1];

    // Initialize parser and process the input file
    Parser p;
    p.run(fn);

    // Retrieve the root of the Abstract Syntax Tree (AST)
    AST::Node *root = p.getRoot();
    if (root == nullptr) { std::cout << "failed to parse\n"; delete root; return 1; }

    try {
        std::cout << *root << '\n';
    } catch (int ec) {
        // Return error code if an exception occurs during compilation
        delete root;
        return ec;
    }

    // Semantic analysis.
    SEM::Env env;
    try {
        root->infer_type(env);
        IR::Code code;
        root->codegen(code);
    }
    catch (int ec) {
        delete root;
        return ec;
    }

    delete root;
    return 0;
}
