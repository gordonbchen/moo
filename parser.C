#include "parser.H"
#include <iostream>
#include <iomanip>
#include "build/grammar.h"

Parser::Parser() {}
Parser::~Parser() {}

void Parser::run(const char* fn)
{
   extern int yyparse(Parser&);
   extern FILE* yyin;
   //extern int yydebug;
   //yydebug = 1;
   if (fn!=0)
     yyin = fopen(fn, "r");
   _failed = false;
   _root = nullptr;
   yyparse(*this);
}

void Parser::reportSyntaxError(YYLTYPE* loc,const char *msg) {
   _failed = true;
   std::cerr << loc->first_line << "-"
             << loc->first_column << " : "
             << msg << std::endl;
}

int yyerror(YYLTYPE* loc,Parser &p, const char *s) {
    p.reportSyntaxError(loc,s);
    return 0;
}

