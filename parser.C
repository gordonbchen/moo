#include "build/grammar.h"
#include "parser.H"
#include <cerrno>
#include <cstdio>
#include <iostream>
#include <system_error>

std::unique_ptr<AST::Node> Parser::run(const char *fn) {
    extern void yyrestart(FILE *);
    std::unique_ptr<FILE, decltype(&std::fclose)> file(nullptr, &std::fclose);
    if (fn != nullptr) {
        file.reset(std::fopen(fn, "r"));
        if (!file) {
            throw std::system_error(errno, std::generic_category(), fn);
        }
    }

    yyrestart(file ? file.get() : stdin);
    _failed = false;
    // Bison can reduce Top before it rejects trailing input.
    if (yyparse(*this) != 0 || _failed) {
        _root.reset();
    }
    return std::move(_root);
}

void Parser::reportSyntaxError(YYLTYPE *loc, const char *msg) {
    _failed = true;
    std::cerr << loc->first_line << "-" << loc->first_column << " : " << msg << std::endl;
}

int yyerror(YYLTYPE *loc, Parser &p, const char *s) {
    p.reportSyntaxError(loc, s);
    return 0;
}
