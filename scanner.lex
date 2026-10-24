%{
   #include "ast.H"
   #include "grammar.h"
   #include <iostream>
   #include <iomanip>

    int yycolumn = 1;
#define YY_DECL int yylex(YYSTYPE *yylval_param, YYLTYPE *yylloc_param)
#define YY_USER_ACTION            \
    yylloc_param->first_line = yylineno;   \
    yylloc_param->first_column = yycolumn; \
    yylloc_param->last_line = yylineno; \
    yylloc_param->last_column = yycolumn + yyleng - 1; \
    yycolumn += yyleng;
%}
DIGIT    [0-9]
ID       [a-zA-Z_][a-zA-Z0-9_]*
NUMBER   {DIGIT}+

%option yylineno
%option noyywrap
%%

{NUMBER}  {
   yylval->val = atoi(yytext);
   return NUMBER;
}

==                    { return TEQ;}
\<                    { return '<';}
\>                    { return '>';}
\<=                   { return LEQ;}
\>=                   { return GEQ;}
!=                    { return NEQ;}
&&                    { return TAND;}
\|\|                  { return TOR;}
\[\]                  { return TDB;}
(\[|\]|\(|\)|\+|\-|\*|\/|;|\{|\}|=|\.|,|!) { return yytext[0];}
if                    { return TIF;}
else                  { return TELSE;}
class                 { return TCLASS;}
extends               { return TEXTENDS;}
while                 { return TWHILE;}
return                { return TRETURN;}
this                  { return THIS;}
true                  { return TRUE;}
false                 { return FALSE;}
int                   { return TINT;}
bool                  { return TBOOL;}
void                  { return TVOID;}
new                   { return TNEW;}
{ID} {
   yylval->id = strdup(yytext); // must copy the string. Can't use the constant.
   return TID;
}

[ \t]*  ;
\n      { yycolumn = 1;}

\/\/.*\n { yycolumn = 1;}

