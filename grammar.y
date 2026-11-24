%{
#include <math.h>
#include <stdlib.h>
#include <list>
#define YYERROR_VERBOSE
%}

%code requires {
#include "parser.H"
#include "ast.H"
}

%union {
    int   val;
    char *id;

    std::vector<AST::Binding*>* bindings;
    AST::Binding* binding;

    AST::Type* type;

    std::vector<AST::Param*>* opt_params;
    AST::Param* param;

    AST::Stmt* stmt;
    AST::Expr* expr;
}

%{
   int yyerror(YYLTYPE* loc,Parser& p,const char* s);
   int yylex(YYSTYPE*,YYLTYPE* llocp);
   extern "C" int yywrap() {  /* This is to _chain_ scanning several files */
      return 1;
   }
%}

%locations
%define api.pure
%define parse.error detailed
%parse-param { Parser& parser }

%destructor { delete $$; } <expr> <stmt> <param> <type> <binding>
%destructor { for (auto p : *$$) {delete p; }; delete $$; } <opt_params> <bindings>
%destructor { free($$); } <id>

%token <val> INT TRUE FALSE
%token <id>  TID
%token TIF TTHEN TELSE TEQ NEQ TAND TOR TINT TBOOL TUNIT TFUNC TLET

%left TOR
%left TAND
%left TEQ NEQ
%nonassoc '<' '>' LEQ GEQ
%left '+' '-'
%left '*' '/'
%precedence  '!'
%right TARROW

%type <bindings> bindings
%type <binding> binding

%type <type> type opt_type

%type <opt_params> opt_params
%type <param> param

%type <stmt> stmt
%type <expr> atom apply unary binary expr stmt_seq

%expect 0
%%


Top: bindings                            { parser.saveRoot(new AST::Program($1)); }
   ;

bindings:
    %empty                               { $$ = new std::vector<AST::Binding*>(); }
  | bindings binding                     { $1->push_back($2); $$ = $1; }
  ;

binding:
    TLET TID opt_type '=' expr ';'       { $$ = new AST::Binding($2, $3, $5); }
  ;
opt_type:
    %empty                               { $$ = nullptr; }
  | ':' type                             { $$ = $2; }
  ;
type:
    TINT                                 { $$ = new AST::IntType(); }
  | TBOOL                                { $$ = new AST::BoolType(); }
  | TUNIT                                { $$ = new AST::UnitType(); }
  | '(' type ')'                         { $$ = $2; }
  | type TARROW type                     { $$ = new AST::FuncType($1, $3); }
  ;

opt_params:
    %empty                               { $$ = new std::vector<AST::Param*>(); }
  | opt_params param                     { $1->push_back($2); $$ = $1; }
  ;
param:
    TID                                  { $$ = new AST::NamedParam($1); }
  | TUNIT                                { $$ = new AST::UnitParam(); }
  ;

stmt_seq:
    stmt stmt_seq                        { $$ = new AST::StmtThenExpr($1, $2); }
  | expr                                 { $$ = $1; }
  ;
stmt:
    binding                              { $$ = $1; }
  | expr ';'                             { $$ = new AST::ExprStmt($1); }
  ;


expr:
    TIF expr TTHEN expr TELSE expr       { $$ = new AST::IfTE($2, $4, $6); }
  | binary                               { $$ = $1; }
  ;

binary:
    binary TOR binary                    { $$ = new AST::IfTE($1, new AST::Bool(true), $3); }
  | binary TAND binary                   { $$ = new AST::IfTE($1, $3, new AST::Bool(false)); }
  | binary TEQ binary                    { $$ = AST::get_binary_call("__eq", $1, $3); }
  | binary NEQ binary                    { $$ = AST::get_binary_call("__neq", $1, $3); }
  | binary '<' binary                    { $$ = AST::get_binary_call("__lt", $1, $3); }
  | binary '>' binary                    { $$ = AST::get_binary_call("__gt", $1, $3); }
  | binary LEQ binary                    { $$ = AST::get_binary_call("__lte", $1, $3); }
  | binary GEQ binary                    { $$ = AST::get_binary_call("__gte", $1, $3); }
  | binary '+' binary                    { $$ = AST::get_binary_call("__add", $1, $3); }
  | binary '-' binary                    { $$ = AST::get_binary_call("__sub", $1, $3); }
  | binary '*' binary                    { $$ = AST::get_binary_call("__mul", $1, $3); }
  | binary '/' binary                    { $$ = AST::get_binary_call("__div", $1, $3); }
  | unary                                { $$ = $1; }
  ;

unary:
    '!' unary                            { $$ = AST::get_unary_call("__not", $2); }
  | '-' unary                            { $$ = AST::get_binary_call("__sub",new AST::Int(0),$2); }
  | apply                                { $$ = $1; }
  ;

apply:
    apply atom                           { $$ = new AST::Apply($1, $2); }
  | atom                                 { $$ = $1; }
  ;

atom:
    INT                                  { $$ = new AST::Int($1); }
  | TRUE                                 { $$ = new AST::Bool(true); }
  | FALSE                                { $$ = new AST::Bool(false); }
  | TUNIT                                { $$ = new AST::Unit(); }
  | TID                                  { $$ = new AST::Identifier($1); }
  | '(' stmt_seq ')'                     { $$ = $2; }
  | TFUNC opt_params '(' stmt_seq ')'    { $$ = AST::desugar_func($2, $4); }
  ;
%%
