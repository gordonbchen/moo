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

%token <val> NUMBER TRUE FALSE
%token <id>  TID
%token <smb> TIF TTHEN TELSE TEQ NEQ TAND TOR TINT TBOOL TUNIT TFUNC TLET

%left TOR
%left TAND
%left TEQ NEQ
%nonassoc '<' '>' LEQ GEQ
%left '+' '-'
%left '*' '/'
%precedence  '!'
%right TARROW

%type <program> program
%type <bindings> bindings

%type <params> params
%type <param> param

%type <block> block
%type <statements> opt_statements
%type <statement> binding statement
%type <type> type
%type <expr> atom apply unary binary expr func



%%
Top: program { parser.saveRoot($1); };

program:
    binding
  | program binding
  ;

binding:
    TLET TID opt_type_annot '=' expr ';'
  ;
opt_type_annot:
  | %empty
  | ':' type
type:
    TINT
  | TBOOL
  | TUNIT
  | '(' type ')'
  | type TARROW type
  ;

func:
    TFUNC params block
  ;

params:
    param
  | params param;
param:
    TID
  | TUNIT
  | '_'
  ;

block:
    '{' opt_statements expr '}'
  ;
opt_statements:
    %empty
  | opt_statements statement
  ;
statement:
    binding
  | expr ';'
  ;


expr:
    TIF expr TTHEN expr TELSE expr
  | binary
  ;

binary:
    binary TOR binary
  | binary TAND binary
  | binary TEQ binary
  | binary NEQ binary
  | binary '<' binary
  | binary '>' binary
  | binary LEQ binary
  | binary GEQ binary
  | binary '+' binary
  | binary '-' binary
  | binary '*' binary
  | binary '/' binary
  | unary
  ;

unary:
    '!' unary
  | '-' unary
  | apply
  ;

apply:
    apply atom
  | atom
  ;

atom:
    NUMBER
  | TRUE
  | FALSE
  | TUNIT
  | TID
  | '(' expr ')'
  | block
  | func
  ;
%%
