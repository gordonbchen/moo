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

    AST::Type *type;

    AST::Expr *expr;
    std::list<AST::Expr *> *exprs;

    AST::Stmt *stmt;
    std::list<AST::Stmt *> *stmts;

    AST::Decl *decl;
    std::list<AST::Decl *> *decls;

    AST::Class *ast_class;
    std::list<AST::Class *> *classes;

    AST::Program *program;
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
%expect 1  // we can deal with 1 shift-reduce (dangling else)

%token <val> NUMBER TRUE FALSE
%token <id>  TID THIS
%token <smb> TIF TELSE TEQ NEQ TAND TOR TNEW  TINT TBOOL TVOID TDB
%token <smb> TRETURN TWHILE TCLASS TEXTENDS

%left TOR
%left TAND
%left '<' '>' LEQ GEQ
%left TEQ NEQ
%left '+' '-'
%left '*' '/'
%left '!'
%left '('
%left '['
%left '.'

%type <type>    type real_type

%type <expr>    lvalue expr
%type <exprs>   actuals opt_actuals

%type <stmt>    statement statement_block if opt_else
%type <stmts>   opt_statements

%type <decl>    formal decl
%type <decls>   formals opt_formals opt_decls

%type <ast_class> classDecl
%type <classes>   classList

%type <program> program


%%
Top: program { parser.saveRoot($1); };

program: classList         { $$ = new AST::Program($1); };

classList:
    classDecl              { $$ = new std::list<AST::Class *>{$1}; }
  | classList classDecl    { $1->push_back($2); $$ = $1; }
  ;
classDecl:
    TCLASS TID '{' opt_decls '}' ';'                  { $$ = new AST::BClass($2, $4); }
  | TCLASS TID TEXTENDS TID '{' opt_decls '}' ';'     { $$ = new AST::DClass($2, $4, $6); }
  ;

opt_decls:
    %empty            { $$ = new std::list<AST::Decl *>(); }
  | opt_decls decl    { $1->push_back($2); $$ = $1; }
  ;
decl:
    type TID ';'                                   { $$ = new AST::Attribute($1, $2); }
  | type TID '(' opt_formals ')' statement_block   { $$ = new AST::Method($1, $2, $4, $6); }
  | TID '(' opt_formals ')' statement_block        { $$ = new AST::Constructor($1, $3, $5); }
  ;

opt_formals:
    %empty                  { $$ = new std::list<AST::Decl *>(); }
  | formals                 { $$ = $1; }
  ;
formals:
    formal                  { $$ = new std::list<AST::Decl *>{$1}; }
  | formals ',' formal      { $1->push_back($3); $$ = $1; }
  ;
formal: type TID            { $$ = new AST::Formal($1, $2); };


statement:
    expr ';'                              { $$ = new AST::StmtExpr($1); }
  // TODO: why are some things TID vs Identifier?
  | type TID ';'                          { $$ = new AST::StmtLocalDecl($1, new AST::Identifier($2)); }
  | lvalue '=' expr ';'                   { $$ = new AST::StmtAssign($1, $3); }
  | statement_block                       { $$ = $1; }
  | TWHILE '(' expr ')' statement         { $$ = new AST::While($3, $5); }
  | if                                    { $$ = $1; }
  | TRETURN expr ';'                      { $$ = new AST::Return($2); }
  | ';'                                   { $$ = new AST::Stmt(); }
  ;

statement_block: '{' opt_statements '}'   { $$ = new AST::Block($2); };
opt_statements:
    %empty                                { $$ = new std::list<AST::Stmt *>(); }
  | opt_statements statement              { $1->push_back($2); $$ = $1; }
  ;

if:
  TIF '(' expr ')' statement opt_else     { $$ = new AST::IfTE($3, $5, $6); };
opt_else:
    %empty                                { $$ = nullptr; }
  | TELSE statement                       { $$ = $2; }
  ;


expr:
    expr TOR expr                    { $$ = new AST::Or($1, $3); }
  | expr TAND expr                   { $$ = new AST::And($1, $3); }

  | expr '<' expr                    { $$ = new AST::LThen($1, $3); }
  | expr '>' expr                    { $$ = new AST::GThen($1, $3); }
  | expr LEQ expr                    { $$ = new AST::LEThen($1, $3); }
  | expr GEQ expr                    { $$ = new AST::GEThen($1, $3); }

  | expr TEQ expr                    { $$ = new AST::Equal($1, $3); }
  | expr NEQ expr                    { $$ = new AST::NEqual($1, $3); }

  | expr '+' expr                    { $$ = new AST::Add($1, $3); }
  | expr '-' expr                    { $$ = new AST::Sub($1, $3); }

  | expr '*' expr                    { $$ = new AST::Mul($1, $3); }
  | expr '/' expr                    { $$ = new AST::Div($1, $3); }

  | '!' expr                         { $$ = new AST::Not($2); }
  | '-' expr                         { $$ = new AST::Opposite($2); }

  | NUMBER                           { $$ = new AST::Number($1); }
  | TRUE                             { $$ = new AST::Boolean(1); }
  | FALSE                            { $$ = new AST::Boolean(0); }
  | '(' expr ')'                     { $$ = $2; }
  | lvalue                           { $$ = $1; }
  | TNEW TID '(' opt_actuals ')'     { $$ = new AST::InstantiateObject(new AST::Identifier($2), $4); }
  | TNEW type '[' expr ']'           { $$ = new AST::InstantiateArray($2, $4); }
  ;


lvalue:
    TID                                  { $$ = new AST::Identifier($1); }
  | lvalue '.' TID                       { $$ = new AST::Deref($1, $3); }
  | lvalue '.' TID '(' opt_actuals ')'
    {$$ = new AST::MthCall(new AST::Deref($1, $3), $5); }
  | TID '(' opt_actuals ')'
    {$$ = new AST::MthCall(new AST::Deref(new AST::Identifier("this"), $1), $3); }
  | lvalue '[' expr ']'                  { $$ = new AST::ArrayIndex($1, $3); }
  | THIS                                 { $$ = new AST::Identifier("this"); }
  ;

opt_actuals:
    %empty                    { $$ = new std::list<AST::Expr *>(); }
  | actuals                   { $$ = $1; }
  ;
actuals:
    expr                      { $$ = new std::list<AST::Expr *>{$1}; }
  | actuals ',' expr          { $1->push_back($3); $$ = $1; }
  ;


type:
    real_type        { $$ = $1; }
  | real_type TDB    { $$ = new AST::TypeArray($1); }
  ;
real_type:
    TINT             { $$ = new AST::TypeInt(); }
  | TBOOL            { $$ = new AST::TypeBool(); }
  | TVOID            { $$ = new AST::TypeVoid(); }
  | TID              { $$ = new AST::TypeClass(new AST::Identifier($1)); }
  ;
%%
