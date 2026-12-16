#ifndef __PARSER_H
#define __PARSER_H

#include "ast.H"

struct YYLTYPE;

class Parser {
    AST::Node *_root;
    bool _failed;

  public:
    Parser();
    ~Parser();
    void run(const char *fn = 0);
    void saveRoot(AST::Node *root) {
        if (!_failed)
            _root = root;
        else
            _root = nullptr;
    }
    AST::Node *getRoot() { return _root; }
    void reportSyntaxError(YYLTYPE *loc, const char *msg);
};

#endif
