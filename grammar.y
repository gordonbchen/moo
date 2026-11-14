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

    AST::Block* block;
    std::vector<AST::Stmt*>* opt_stmts;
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

%destructor { delete $$; } <expr> <stmt> <block> <param> <type> <binding>
%destructor { for (auto p : *$$) {delete p; }; delete $$; } <opt_stmts> <opt_params> <bindings>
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

%type <block> block
%type <opt_stmts> opt_stmts
%type <stmt> stmt

%type <expr> atom apply unary binary expr
%%


Top: bindings                        { parser.saveRoot(new AST::Program($1)); }
   ;

bindings:
    %empty                           { $$ = new std::vector<AST::Binding*>(); }
  | bindings binding                 { $1->push_back($2); $$ = $1; }
  ;

binding:
    TLET TID opt_type '=' expr ';'   { $$ = new AST::Binding($2, $3, $5); }
  ;
opt_type:
    %empty                           { $$ = nullptr; }
  | ':' type                         { $$ = $2; }
  ;
type:
    TINT                             { $$ = new AST::IntType(); }
  | TBOOL                            { $$ = new AST::BoolType(); }
  | TUNIT                            { $$ = new AST::UnitType(); }
  | '(' type ')'                     { $$ = $2; }
  | type TARROW type                 { $$ = new AST::FuncType($1, $3); }
  ;

opt_params:
    %empty                           { $$ = new std::vector<AST::Param*>(); }
  | opt_params param                 { $1->push_back($2); $$ = $1; }
  ;
param:
    TID                              { $$ = new AST::NamedParam($1); }
  | TUNIT                            { $$ = new AST::UnitParam(); }
  ;

block:
    '{' opt_stmts expr '}'           { $$ = new AST::Block($2, $3); }
  ;
opt_stmts:
    %empty                           { $$ = new std::vector<AST::Stmt*>(); }
  | opt_stmts stmt                   { $1->push_back($2); $$ = $1; }
  ;
stmt:
    binding                          { $$ = $1; }
  | expr ';'                         { $$ = new AST::ExprStmt($1); }
  ;


expr:
    TIF expr TTHEN expr TELSE expr   { $$ = new AST::IfTE($2, $4, $6); }
  | binary                           { $$ = $1; }
  ;

binary:
    binary TOR binary                { $$ = new AST::Or($1, $3); }
  | binary TAND binary               { $$ = new AST::And($1, $3); }
  | binary TEQ binary                { $$ = new AST::EQ($1, $3); }
  | binary NEQ binary                { $$ = new AST::NEQ($1, $3); }
  | binary '<' binary                { $$ = new AST::LT($1, $3); }
  | binary '>' binary                { $$ = new AST::GT($1, $3); }
  | binary LEQ binary                { $$ = new AST::LTE($1, $3); }
  | binary GEQ binary                { $$ = new AST::GTE($1, $3); }
  | binary '+' binary                { $$ = new AST::Add($1, $3); }
  | binary '-' binary                { $$ = new AST::Sub($1, $3); }
  | binary '*' binary                { $$ = new AST::Mul($1, $3); }
  | binary '/' binary                { $$ = new AST::Div($1, $3); }
  | unary                            { $$ = $1; }
  ;

unary:
    '!' unary                        { $$ = new AST::Not($2); }
  | '-' unary                        { $$ = new AST::Negate($2); }
  | apply                            { $$ = $1; }
  ;

apply:
    apply atom                       { $$ = new AST::Apply($1, $2); }
  | atom                             { $$ = $1; }
  ;

atom:
    INT                              { $$ = new AST::Int($1); }
  | TRUE                             { $$ = new AST::Bool(true); }
  | FALSE                            { $$ = new AST::Bool(false); }
  | TUNIT                            { $$ = new AST::Unit(); }
  | TID                              { $$ = new AST::Identifier($1); }
  | '(' expr ')'                     { $$ = $2; }
  | block                            { $$ = $1; }
  | TFUNC opt_params block           { $$ = new AST::Func($2, $3); }
  ;
%%
