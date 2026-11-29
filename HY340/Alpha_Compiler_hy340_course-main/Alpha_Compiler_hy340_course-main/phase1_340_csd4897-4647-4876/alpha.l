/* project phase1 earino 24
csd4897 csd4746 csd
 */
%option noyywrap yylineno 
// Epiloges gia to Flex: xoris yywrap kai me metrisi grammon

%{
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cmath>
#include <memory>
#include <algorithm>

#define RED_COLOR "\033[1;31m"
#define RESET_COLOR "\033[0m"

extern FILE* yyin;
extern char* yytext;
extern int yylineno; // Arithmos trexousas grammis
void* yylval;    // Metavliti gia tin apothikefsi ton xaraktiristikon tou token


typedef struct alpha_token_t {
    int line;             
    int token_no;          
    std::string content;   
    std::string category;  
    std::string subcategory; 
    union {
        char* string_value;    
         long long int_value;     
        double real_value;     
        int enumerated;      
    } value;
} alpha_token_t;


std::vector<int> comment_start_lines;             // Apothikefsi ton grammon pou arxizoun ta sxolia
int string_start_line = 0;                        // Grammi pou arxizei ena string
int token_number = 0;                             // Afxon arithmos token
int comment_depth = 0;                            // Vathos foliasmaton sxolion
int outermost_comment_line = -1;                  // Grammi tou exoterikou sxoliou
std::vector<alpha_token_t> comment_tokens_buffer; // Prosorini apothikefsi sxolion
bool has_unclosed_comment = false;                // Flag gia mi kleismena sxolia
int alpha_yylex(void* ylval);                     //  kyrias synartisis




void push_comment_start_line(int line) {
    if (comment_depth == 0) {
        outermost_comment_line = line;
        comment_tokens_buffer.clear();
    }
    comment_start_lines.push_back(line);
    comment_depth++;
}





void print_token(const alpha_token_t& token) {
    if (token.category == "REALCONST") {
        char formatted[20];
        std::snprintf(formatted, sizeof(formatted), "%.10f", token.value.real_value);
        std::cout << token.line << ": #" << token.token_no << " \"" << token.content 
                  << "\" REALCONST " << formatted << " <-real\n";
    } else if (token.category == "KEYWORD") {
        std::cout << token.line << ": #" << token.token_no << " \"" << token.content 
                  << "\" KEYWORD " << token.subcategory << " <-enumerated\n";
    } else {
        const std::string annotation = "<-enumerated";
        if (token.category == "STRING") {
  std::cout << token.line << ": #" << token.token_no << " \"" << token.content 
                  << "\" STRING " << token.content << " <-char*\n";

} else if (token.category == "IDENT") {
            std::cout << token.line << ": #" << token.token_no << " \"" << token.content 
                      << "\" IDENT " << token.content << " <-char*\n";
        } else if (token.category == "CONST_INT") {
            std::cout << token.line << ": #" << token.token_no << " \"" << token.content 
                      << "\" INTCONST " << token.value.int_value << " <-int\n";
        } else {
            std::cout << token.line << ": #" << token.token_no << " \"" << token.content 
                      << "\" " << token.category << " " << token.subcategory << " " << annotation << "\n";
        }
    }
}

/* Synartisi gia ektyposi ton apothikeymenon sxolion, Xrisimopoieitai gia emfolevmena sxolia - to lexer kathysterei
   tin ektyposi eos to kleisimo tou exoterikou sxoliou. */
void flush_comment_tokens() {
    for (const auto& token : comment_tokens_buffer) { // Gia kathe apothikevmeno sxolio
        print_token(token); 
    }
    comment_tokens_buffer.clear();
}


%}

%x COMMENT_MULTILINE

%%

[ \t]+ ;

\r?\n ;

"if"|"else"|"while"|"for"|"function"|"return"|"break"|"continue"|"and"|"or"|"local"|"true"|"false"|"nil"|"not" {
    alpha_token_t* token = static_cast<alpha_token_t*>(yylval);
    token->line = yylineno;
    token->token_no = ++token_number;
    token->content = std::string(yytext);
    token->category = "KEYWORD";
    std::string upper = std::string(yytext);
    std::transform(upper.begin(), upper.end(), upper.begin(),[](unsigned char c){ return std::toupper(c); });
    token->subcategory = upper;
    token->value.enumerated = 1;  
    print_token(*token);
}



"="|"+"|"-"|"*"|"/"|"%"|"=="|"!="|"++"|"--"|">"|"<"|">="|"<=" {
    const char* name = "UNKNOWN_OPERATOR";
    if (std::string(yytext) == "=") name = "ASSIGN";
    else if (std::string(yytext) == "+") name = "PLUS";
    else if (std::string(yytext) == "-") name = "MINUS";
    else if (std::string(yytext) == "*") name = "MULTIPLY";
    else if (std::string(yytext) == "/") name = "DIVIDE";
    else if (std::string(yytext) == "%") name = "MODULO";
    else if (std::string(yytext) == "==") name = "EQUAL";
    else if (std::string(yytext) == "!=") name = "NOT_EQUAL";
    else if (std::string(yytext) == "++") name = "INCREMENT";
    else if (std::string(yytext) == "--") name = "DECREMENT";
    else if (std::string(yytext) == ">") name = "GREATER_THAN";
    else if (std::string(yytext) == "<") name = "LESS_THAN";
    else if (std::string(yytext) == ">=") name = "GREATER_EQUAL";
    else if (std::string(yytext) == "<=") name = "LESS_EQUAL";
    alpha_token_t* token = static_cast<alpha_token_t*>(yylval);
    token->line = yylineno;
    token->token_no = ++token_number;
    token->content = std::string(yytext);
    token->category = "OPERATOR";
    token->subcategory = name;
    token->value.enumerated = 1;
    print_token(*token);
}

[{}()\[\];,:\.]|"::"|".." {
    const char* name = "UNKNOWN_PUNCTUATION";
    if (std::string(yytext) == "(") name = "LEFT_PARENTHESIS";
    else if (std::string(yytext) == ")") name = "RIGHT_PARENTHESIS";
    else if (std::string(yytext) == "{") name = "LEFT_BRACE";
    else if (std::string(yytext) == "}") name = "RIGHT_BRACE";
    else if (std::string(yytext) == "[") name = "LEFT_SQUARE_BRACE";
    else if (std::string(yytext) == "]") name = "RIGHT_SQUARE_BRACE";
    else if (std::string(yytext) == ";") name = "SEMICOLON";
    else if (std::string(yytext) == ",") name = "COMMA";
    else if (std::string(yytext) == ":") name = "COLON";
    else if (std::string(yytext) == "::") name = "SCOPE_RESOLUTION";
    else if (std::string(yytext) == ".") name = "DOT";
    else if (std::string(yytext) == "..") name = "DOUBLE_DOT";
    alpha_token_t* token = static_cast<alpha_token_t*>(yylval);
    token->line = yylineno;
    token->token_no = ++token_number;
    token->content = std::string(yytext);
    token->category = "PUNCTUATION";
    token->subcategory = name;
    token->value.enumerated = 1;
    print_token(*token);
}

[a-zA-Z_][a-zA-Z0-9_]* {
    alpha_token_t* token = static_cast<alpha_token_t*>(yylval);
    token->line = yylineno;
    token->token_no = ++token_number;
    token->content = std::string(yytext);
    token->category = "IDENT";
    token->subcategory = "";
    token->value.string_value = strdup(yytext);
    print_token(*token);
}

[0-9]+ {
    alpha_token_t* token = static_cast<alpha_token_t*>(yylval);
    token->line = yylineno;
    token->token_no = ++token_number;
    token->content = std::string(yytext);
    token->category = "CONST_INT";
    token->subcategory = "";
    errno = 0;
    long long val = strtoll(yytext, NULL, 10);
    token->value.int_value = val;
    print_token(*token);
}



[0-9]+"."[0-9]*([eE][-+]?[0-9]+)? {
    alpha_token_t* token = static_cast<alpha_token_t*>(yylval);
    token->line = yylineno;
    token->token_no = ++token_number;
    token->content = std::string(yytext);
    token->category = "REALCONST";
    token->subcategory = "";
    token->value.real_value = std::stod(yytext);
    
    print_token(*token);
}


[eE][-+]?[0-9]+ {
    alpha_token_t* token = static_cast<alpha_token_t*>(yylval);
    token->line =  yylineno;
    token->token_no = ++token_number;
    token->content = std::string(yytext);
    token->category = "REALCONST";
    token->subcategory = "";
    token->value.real_value = std::stod(yytext);
    print_token(*token);
}

"//"[^\n]* {
    alpha_token_t* token = static_cast<alpha_token_t*>(yylval);
    token->line = yylineno;
    token->token_no = ++token_number;
    token->content = "";
    token->category = "COMMENT";
    token->subcategory = "LINE_COMMENT";
    token->value.enumerated = 1;
    print_token(*token);
}

"/*" {
    push_comment_start_line(yylineno);
    BEGIN(COMMENT_MULTILINE);
}


<COMMENT_MULTILINE>{
    "/*" {
        // Synantisame ena neo anoigma sxoliou mesa se allo sxolio
       push_comment_start_line(yylineno);
    }
    "*/" {
        int actual_start_line;
        if (comment_depth > 0) {
            // Meiwsi tou vathous sxolion kai enimerosi tis grammis enarksis
            comment_depth--;
            actual_start_line = comment_start_lines.back();
            comment_start_lines.pop_back();
        } else {
             // Sfalma - prospatheia kleisimatos sxoliou pou den exei anoiksei
            std::cerr << "Error: No block comment to exit at line " <<yylineno  << ".\n";
            actual_start_line = -1;
        }
        // Dimiourgia token gia to sxolio
        alpha_token_t token;
        token.line = outermost_comment_line; // Apothikevoume grammi tou exoterikou sxoliou
        token.token_no = ++token_number;
        token.category = "COMMENT";
        token.subcategory = comment_depth > 0 ? "NESTED_COMMENT" : "BLOCK_COMMENT";
        // To periexomeno einai to euros ton grammon tou sxoliou
        std::string contentRange = std::to_string(actual_start_line) + "-" + std::to_string(yylineno );
        token.content = contentRange;
        token.value.enumerated = 1;
        // Prosthiki sto buffer - den ektypwnoume amesa
        comment_tokens_buffer.push_back(token);
        
        if (comment_depth == 0) {
             // An epistrefame sto arxiko epipedo, ektypose ola ta sxolia
            flush_comment_tokens();
            outermost_comment_line = -1;
            // Epistrofi sthn arxikh katastasi tou lexer
            BEGIN(INITIAL);
        }
    }
     // Opoidipote allos xaraktiras i allagi grammis mesa se sxolio ton agnooume
.|\n {  }
// An ftasoume sto telos tou arxeiou enw eimaste mesa se sxolio
   <<EOF>> {
    has_unclosed_comment = true;
    std::cerr << RED_COLOR << "Error: comment not closed" << RESET_COLOR << std::endl;
    // Katharisma tou buffer (den tha ektypwsoume ta sxolia)
    comment_tokens_buffer.clear();
    yyterminate();
}
}

\"([^\\\"]|\\.)*\" {
     // Apothikefsi tis arxikis grammis tou string
    int token_start_line = yylineno;
    std::string unescapedContent;
    std::string warning_message;
    size_t len = static_cast<size_t>(yyleng);
    
 // Metrisi ton allagwn grammis mesa sto string
    int newlines_in_token = 0;
    for (size_t i = 0; i < len; i++) {
        if (yytext[i] == '\n') {
            newlines_in_token++;
        }
    }
    
 // Epexergasia ton escape sequences sto string
    for (size_t i = 1; i < len - 1; i++) {
        if (yytext[i] == '\\' && i + 1 < len - 1) {
            // Metatropi ton anagnwrismenwn escape sequences
            switch (yytext[i + 1]) {
                case 'n': unescapedContent += '\n'; break;
                case 't': unescapedContent += '\t'; break;
                case '\"': unescapedContent += '\"'; break;
                case '\\': unescapedContent += '\\'; break;
                default:
                    warning_message = std::string("unknown escape sequence: '\\") + yytext[i + 1] + "'";
                    std::cerr << RED_COLOR << warning_message << RESET_COLOR << std::endl;
                    unescapedContent += '\\';
                    unescapedContent += yytext[i + 1];
                    break;
            }
            i++; // Proxwrame ena xaraktira parapano logo tou escape sequence
        } else {
             // Apli prosthiki xaraktira
            unescapedContent += yytext[i];
        }
    }
     // Eidiki periptosi gia escaped quotes sto telos tou string
    if (len >= 2 && yytext[len-2] == '\\' && yytext[len-1] == '\"') {
        unescapedContent += '"';
    }
     // Dimiourgia token
    alpha_token_t* token = static_cast<alpha_token_t*>(yylval);
    token->line = token_start_line - newlines_in_token; // Diorthonoyme tin grammi logw newlines
    token->token_no = ++token_number;
    token->content = unescapedContent;
    token->category = "STRING";
    token->subcategory = "";
    token->value.string_value = strdup(unescapedContent.c_str());
    print_token(*token);
}


\"([^\\\"]|\\.)*$ {
    // Periptosi mi kleismenou string 
    fprintf(stderr, "%sError: string not closed at line %d%s\n", RED_COLOR,yylineno , RESET_COLOR);
    exit(1);
}

.|\n {
    // Xeirismo agnwstwn/mi anagnwrisimwn xaraktiron
    printf("%sundefined input: <%s> in line %d%s\n", RED_COLOR, yytext, yylineno , RESET_COLOR);
}


%%

int alpha_yylex(void* ylval) {
    yylval = ylval;
    // Kalese tin flex lexiki analysi kai pare ton typo tou token  
    int tokenType = yylex();
    return tokenType;
}

int main(int argc, char **argv) {  
    std::ofstream outFile;
    // Apothikefsi tou arxikou buffer tou cout gia na boroume na to epanaferome argotera
    std::streambuf* coutbuf = std::cout.rdbuf(); 

    if (argc == 3) {
        outFile.open(argv[2]);
        // Antikatastise to buffer tou cout me to buffer tou arxeiou exodou
        std::cout.rdbuf(outFile.rdbuf());
    }

    // Anoixe to arxeio eisodou
    yyin = fopen(argv[1], "r");
    // Arxikopoiisi domis token
    alpha_token_t token = {}; 
    // Kalesma tis lexikis analysis
    alpha_yylex(&token);
    
    // An den yparchei anoixto sxolio kai o buffer sxolion den einai adeios, 
    // emfanise ta sxolia pou exoun apothikeftei
    if (!has_unclosed_comment && !comment_tokens_buffer.empty()) {
        flush_comment_tokens();
    }
    
    //cleanup
    fclose(yyin);
    if (argc == 3) {
        std::cout.rdbuf(coutbuf);
    }
    return 0;
}