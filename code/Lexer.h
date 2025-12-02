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
        number,         // integer literal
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