%option noyywrap 
%option nounput

%{
#include "parser.tab.hpp"
#include <iostream>
#include <string>
#include <cmath>
#include "icode.h"
%}

%x COMMENT_SINGLE
%x COMMENT_MULTI

%%

[ \t]+ ;

\r?\n {  ++yylineno; }

"if"        { return IF; }
"else"      { return ELSE; }
"while"     { return WHILE; }
"for"       { return FOR; }
"function"  { return FUNCTION; }
"return"    { return RETURN; }
"break"     { return BREAK; }
"continue"  { return CONTINUE; }
"and"       { return AND; }
"or"        { return OR; }
"local"     { return LOCAL; }
"true"      { return TRUE; }
"false"     { return FALSE; }
"nil"       { return NIL; }
"not"       { return NOT; }

"="         { return ASSIGN; }
"+="        { return PLUS_ASSIGN; }  
"+"         { return PLUS; }
"-"         { return MINUS; }
"*"         { return STAR; }
"/"         { return DIV; }
"%"         { return MOD; }
"=="        { return EQUAL; }
"!="        { return NOT_EQUAL; }
"++"        { return PLUS_PLUS; }
"--"        { return MINUS_MINUS; }
">"         { return GREATER; }
"<"         { return LESS; }
">="        { return GREATER_EQUAL; }
"<="        { return LESS_EQUAL; }

"("         { return LEFT_PAREN; }
")"         { return RIGHT_PAREN; }
"{"         { return LEFT_BRACE; }
"}"         { return RIGHT_BRACE; }
"["         { return LEFT_BRACKET; }
"]"         { return RIGHT_BRACKET; }
";"         { return SEMICOLON; }
","         { return COMMA; }
":"         { return COLON; }
"::"        { return SCOPE_RESOLUTION; }
"."         { return DOT; }
".."        { return DOUBLE_DOT; }

[a-zA-Z_][a-zA-Z0-9_]* { 
    yylval.strVal = strdup(yytext); 
    return ID; 
}

[0-9]+"."[0-9]*([eE][-+]?[0-9]+)? { 
    yylval.floatVal = atof(yytext);  
    return REAL_NUMBER; 
}

[0-9]+ { 
    yylval.intVal = atoi(yytext); 
    return NUMBER; 
}

\"([^\\\"]|\\.)*\" { 
    yylval.strVal = strdup(yytext + 1);
    yylval.strVal[strlen(yylval.strVal) - 1] = '\0';
    return STRING; 
}

"//"            { BEGIN(COMMENT_SINGLE); }
<COMMENT_SINGLE>{
    \n          {  ++yylineno; BEGIN(INITIAL); }
    .           ; 
}

"/*"            { BEGIN(COMMENT_MULTI); }
<COMMENT_MULTI>{
    "*/"        { BEGIN(INITIAL); }
    \n          {  ++yylineno; }
    .           ; 
}

. { std::cerr << "Undefined input: " << yytext << " at line " << yylineno << std::endl; }

%%