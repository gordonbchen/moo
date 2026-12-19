#ifndef __PARSER_H
#define __PARSER_H

#include <memory>
#include "ast.H"

struct YYLTYPE;

class Parser {
    std::unique_ptr<AST::Node> _root;
    bool _failed = false;

  public:
    std::unique_ptr<AST::Node> run(const char *fn = nullptr);
    void saveRoot(AST::Node *root) { _root.reset(root); }
    void reportSyntaxError(YYLTYPE *loc, const char *msg);
};

#endif
