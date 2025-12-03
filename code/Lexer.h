#ifndef LEXER_H // conditional compilations(checks whether a macro is not defined)
#define LEXER_H

#include "llvm/ADT/StringRef.h"        // encapsulates a pointer to a C string and its length
#include "llvm/Support/MemoryBuffer.h" // read-only access to a block of memory, filled with the content of a file

class Lexer;

class Token
{
    friend class Lexer; // Lexer can access private and protected members of Token

public:
    enum TokenKind : unsigned short
    {
        eoi,            // end of input
        unknown,        // in case of error at the lexical level
        ident,          // identifier
        number_int,     // integer literal
        number_float,   // float literal
        arrow,          // ->
        assign,         // =
        minus_assign,   // -=
        plus_assign,    // +=
        star_assign,    // *=
        slash_assign,   // /=
        mod_assign,     // %=
        exp_assign,     // ^=
        eq,             // ==
        neq,            // !=
        gt,             // >
        lt,             // <
        gte,            // >=
        lte,            // <=
        comma,          // ,
        semicolon,      // ;
        colon,          // :
        quote,          // "
        plus,           // +
        plus_plus,      // ++      //hanie  
        minus,          // -
        star,           // *
        slash,          // /
        mod,            // %
        exp,            // ^
        l_paren,        // (
        r_paren,        // )
        l_brace,        // {        //hanie
        r_brace,        // }        //hanie
        l_braket,       // [        //hanie
        r_braket,       // ]        //hanie
        KW_int,         // int
        KW_array,       //array   
        KW_if,          // if      //hanie
        KW_else_if,     // else if //hanie
        KW_else,        // else    //hanie
        KW_and,         // and
        KW_or,          // or
        KW_to_int,      // to_int             //Hana
        KW_to_float,    // to_float           //Hana
        KW_to_bool,     // to_bool            //Hana
        KW_abs,         // abs                //Hana
        KW_length,      // length             //Hana
        KW_max,         // max                //Hana
        KW_index,       // index              //Hana
        KW_find,        // find               //Hana
        KW_for ,        //for                //hanie
        KW_foreach ,    //foreach            //hanie
        KW_in ,         //in                 //hanie
        KW_iter,        //iteration          //hanie
        KW_print,       //print              //reza
        KW_var,         //var                //reza
        KW_float,       //float              //reza
        KW_bool,        //bool               //reza
        KW_ADD,         //ADD                //reza
        KW_SUB,         //SUB                //reza
        KW_MUL,         //MUL                //reza
        KW_DIV,         //DIV                //reza
        KW_MOD,         //MOD                //reza
        KW_INC,         //INC                //reza
        KW_DEC,         //DEC                //reza
        KW_PLE,         //PLE                //reza
        KW_MIE,         //MIE                //reza
        KW_AND,         //AND                //reza
        KW_OR,          //OR                 //reza
        KW_match,       //match              //reza
        KW_case,        //case               //reza
        KW_default,     //default            //reza
        KW_break,       //break              //reza
        minus_minus,    //--                 //reza
        KW_true,        //true
        KW_false,       //false
    };

private:
    TokenKind Kind;
    llvm::StringRef Text; // points to the start of the text of the token

public:
    TokenKind getKind() const { return Kind; }
    llvm::StringRef getText() const { return Text; }

    // to test if the token is of a certain kind
    bool is(TokenKind K) const { return Kind == K; }
    bool isOneOf(TokenKind K1, TokenKind K2) const
    {
        return is(K1) || is(K2);
    }
    template <typename... Ts>
    bool isOneOf(TokenKind K1, TokenKind K2, Ts... Ks)
        const { return is(K1) || isOneOf(K2, Ks...); }
    const char* getName() const {
    switch (Kind) {
        case eoi: return "EOI";
        case unknown: return "Unknown";
        case ident: return "Identifier";
        case number_int: return "NumberInteger";
        case number_float: return "NumberFloat";
        case assign: return "Assign";
        case minus_assign: return "MinusAssign";
        case plus_assign: return "PlusAssign";
        case star_assign: return "StarAssign";
        case slash_assign: return "SlashAssign";
        case mod_assign: return "ModAssign";
        case exp_assign: return "ExpAssign";
        case eq: return "Equal";
        case neq: return "NotEqual";
        case gt: return "Greater";
        case lt: return "Less";
        case gte: return "GreaterEqual";
        case lte: return "LessEqual";
        case comma: return "Comma";
        case semicolon: return "Semicolon";
        case colon: return "Colon";
        case arrow: return "Arrow";
        case plus: return "Plus";
        case plus_plus: return "PlusPlus";
        case minus: return "Minus";
        case minus_minus: return "MinusMinus";
        case star: return "Star";
        case slash: return "Slash";
        case mod: return "Mod";
        case exp: return "Exp";
        case l_paren: return "LeftParen";
        case r_paren: return "RightParen";
        case l_brace: return "LeftBrace";
        case r_brace: return "RightBrace";
        case l_braket: return "LeftBracket";
        case r_braket: return "RightBracket";
        case KW_int: return "KW_int";
        case KW_array: return "KW_array";
        case KW_if: return "KW_if";
        case KW_else_if: return "KW_else_if";
        case KW_else: return "KW_else";
        case KW_and: return "KW_and";
        case KW_or: return "KW_or";
        case KW_to_int: return "KW_to_int";
        case KW_to_float: return "KW_to_float";
        case KW_to_bool: return "KW_to_bool";
        case KW_abs: return "KW_abs";
        case KW_length: return "KW_length";
        case KW_max: return "KW_max";
        case KW_index: return "KW_index";
        case KW_find: return "KW_find";
        case KW_for: return "KW_for";
        case KW_foreach: return "KW_foreach";
        case KW_in: return "KW_in";
        case KW_iter: return "KW_iteration";
        case KW_print: return "KW_print";
        case KW_var: return "KW_var";
        case KW_float: return "KW_float";
        case KW_bool: return "KW_bool";
        case KW_ADD: return "KW_ADD";
        case KW_SUB: return "KW_SUB";
        case KW_MUL: return "KW_MUL";
        case KW_DIV: return "KW_DIV";
        case KW_MOD: return "KW_MOD";
        case KW_INC: return "KW_INC";
        case KW_DEC: return "KW_DEC";
        case KW_PLE: return "KW_PLE";
        case KW_MIE: return "KW_MIE";
        case KW_AND: return "KW_AND";
        case KW_OR: return "KW_OR";
        case KW_match: return "KW_match";
        case KW_case: return "KW_case";
        case KW_default: return "KW_default";
        case KW_break: return "KW_break";
        case KW_true: return "KW_true";
        case KW_false: return "KW_false";
        case quote: return "Quote";
        default: return "UnknownToken";
    }
}

};

class Lexer
{
    const char *BufferStart; // pointer to the beginning of the input
    const char *BufferPtr;   // pointer to the next unprocessed character

public:
    Lexer(const llvm::StringRef &Buffer)
    {
        BufferStart = Buffer.begin();
        BufferPtr = BufferStart;
    }

    void next(Token &token); // return the next token

private:
    void formToken(Token &Result, const char *TokEnd, Token::TokenKind Kind);
};
#endif