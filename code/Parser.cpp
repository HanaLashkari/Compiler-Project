#include "Parser.h"
#include <chrono>
#include <iostream>
#include <string>
#include <sstream>
#include <fstream>

inline thread_local int TRACE_DEPTH = 0;
inline void printIndent() {
    for(int i = 0; i < TRACE_DEPTH; i++)
        std::cout << "  ";
}
class TraceScope {
    public:
        TraceScope(const std::string& name)
            : Name(name), Start(std::chrono::high_resolution_clock::now()) 
        {
            printIndent();
            std::cout << "[ENTER] " << Name << "\n";
            TRACE_DEPTH++;
        }

        ~TraceScope() {
            TRACE_DEPTH--;
            auto End = std::chrono::high_resolution_clock::now();
            auto Duration = std::chrono::duration_cast<std::chrono::microseconds>(End - Start).count();

            printIndent();
            std::cout << "[EXIT] " << Name << " took " << Duration << "us\n";
        }

    private:
        std::string Name;
        std::chrono::high_resolution_clock::time_point Start;
};

#define TRACE_UNIQUE_NAME(base) base##__LINE__
#define TRACE_FUNC() TraceScope TRACE_UNIQUE_NAME(_trace_)(__func__)
#define TRACE_FUNC_MSG(msg) TraceScope TRACE_UNIQUE_NAME(_trace_)(std::string(__func__) + " - " + msg)
#define TRACE_FUNC_TOKEN() \
    std::ostringstream TRACE_UNIQUE_NAME(_oss_); \
    TRACE_UNIQUE_NAME(_oss_) << __func__ << " - Token=[" << Tok.getName() \
                                << "] '" << std::string(Tok.getText()) << "'"; \
    TraceScope TRACE_UNIQUE_NAME(_trace_)(TRACE_UNIQUE_NAME(_oss_).str());

bool haveElse;

// main point is that the whole input has been consumed
Program *Parser::parse()
{
    TRACE_FUNC_TOKEN(); 
        Program *Res = parseProgram();
        if (Res) {
            nlohmann::json j = Res->toJson();
            std::ofstream out("/home/hana/Compiler-Project/ast.json");
            if (!out) {
                std::cerr << "Cannot open file for writing AST JSON\n";
            } else {
                out << j.dump(4);
                out.close();
            }
            out << j.dump(4); 
            out.close();
        }
        return Res;
    
}

Program *Parser::parseProgram()
{
    TRACE_FUNC();
    llvm::SmallVector<AST *> data;

    while (!Tok.is(Token::eoi))
    {
        switch (Tok.getKind())
        {
        case Token::KW_var:
        case Token::KW_array: {
            Declaration *d = parseDec();
            if (d)
            {
                data.push_back(d);
                if (Tok.is(Token::semicolon)) advance(); // consume ';'
            }
            break;
        }
        case Token::KW_ADD:
        case Token::KW_SUB:
        case Token::KW_MUL:
        case Token::KW_DIV:
        case Token::KW_MOD:
        case Token::KW_INC:
        case Token::KW_DEC:
        case Token::KW_PLE:
        case Token::KW_MIE:
        case Token::KW_AND:
        case Token::KW_OR: {
            Assignment* a = parseAssign();
            if (a) data.push_back(a);
            if (Tok.is(Token::semicolon)) advance();
            break;
        }
        case Token::ident: {
            Assignment* a = parseAssign();
            if (a) data.push_back(a);
            if (Tok.is(Token::semicolon)) advance();
            break;
        }
        case Token::KW_if: {
            IfStmt *i = parseIf();
            if (i) data.push_back(i);
            break;
        }
        case Token::KW_for: {
            ForStmt *F = parseFor();
            if (F) data.push_back(F);
            break;
        }
        case Token::KW_foreach: {
            ForeachStmt *fe = parseForeach();
            if (fe) data.push_back(fe);
            break;
        }
        case Token::KW_print: {
            PrintStmt *p = parsePrint();
            if (p) data.push_back(p);
            break;
        }
        case Token::KW_match: {
            MatchStmt *m = parseMatch();
            if (m) data.push_back(m);
            break;
        }
        case Token::KW_to_int:
        case Token::KW_to_float:
        case Token::KW_to_bool:
        case Token::KW_abs: {
            Expr *Res = parseMathFunc();
            if (Res) data.push_back(Res);
            if (Tok.is(Token::semicolon)) advance(); // consume ';'
            break;
        }
        case Token::KW_length:
        case Token::KW_max:
        case Token::KW_index:
        case Token::KW_find:
        case Token::l_braket: {
            Expr *Res = parseArrayFunc();
            if (Res) data.push_back(Res);
            if (Tok.is(Token::semicolon)) advance(); // consume ';'
            break;
        }
        default: {
            std::cerr << "UnExpected1 token '" << Tok.getText().str() << "', skipping.\n";
            advance();
            break;
        }
        if (Tok.is(Token::semicolon)) advance(); // consume ';'
        }
    }

    return new Program(data);
}

Declaration* Parser::parseDec()
{
    TRACE_FUNC_TOKEN(); 
    Declaration::Type VarType;
    llvm::StringRef VarName;
    Expr* Initializer = nullptr;
    std::vector<Expr*> ArrayInitializer;

    if (Tok.is(Token::KW_var)) 
    {
        advance(); // consume 'var'
        if (!Tok.is(Token::ident)) {
            std::cerr << "Expected identifier, got '" << Tok.getText().str() << "'\n";
            advance();
            return nullptr;
        }
        VarName = Tok.getText();
        advance(); // consume identifier

        if (Tok.is(Token::KW_int)) VarType = Declaration::Type::Int;
        else if (Tok.is(Token::KW_float)) VarType = Declaration::Type::Float;
        else if (Tok.is(Token::KW_bool)) VarType = Declaration::Type::Bool;
        else {
            std::cerr << "Expected type (int/float/bool), got '" << Tok.getText().str() << "'\n";
            advance();
            return nullptr;
        }
        advance(); // consume type

        if (Tok.is(Token::assign)) {
            advance();
            Initializer = parseExpr();
        }

        if (Tok.is(Token::semicolon)) advance(); // consume ';'
        return new Declaration(VarName, VarType, Initializer);
    }
    else if (Tok.is(Token::KW_array))
    {
        VarType = Declaration::Type::Array;
        advance(); // consume 'array'

        if (!Tok.is(Token::ident)) {
            std::cerr << "Expected identifier after 'array', got '" << Tok.getText().str() << "'\n";
            advance();
        }
        VarName = Tok.getText();
        advance(); // consume identifier

        if (Tok.is(Token::assign)) {
            advance(); // consume '='
            if (!Tok.is(Token::l_braket)){
                std::cerr << "Expected '[', got '" << Tok.getText().str() << "'\n";
                advance();
            }
            advance(); // consume '['
            
            Expr* First = parseExpr();

            if (Tok.is(Token::KW_for))
            {
                advance();
                if (!Tok.is(Token::ident)) {
                    std::cerr << "Expected 'identifier', got '" << Tok.getText().str() << "'\n";
                    advance();
                }
                Final* LoopVar = new Final(Final::Ident, Tok.getText());
                advance();

                if (!Tok.is(Token::KW_in)) 
                {
                    std::cerr << "Expected 'in', got '" << Tok.getText().str() << "'\n";
                    advance();
                }
                advance();

                Expr* Source = parseExpr();
                Logic* Cond = nullptr;

                if (Tok.is(Token::KW_if)) {
                    advance();
                    Cond = parseLogic();
                }else{
                    std::cerr << "Expected 'if', got '" << Tok.getText().str() << "'\n";
                    advance();
                }

                if (!Tok.is(Token::r_braket))
                {
                    std::cerr << "Expected ']', got '" << Tok.getText().str() << "'\n";
                    advance();
                }
                advance();

                return new Declaration(
                        VarName,
                        Declaration::Type::Array,
                        new RangeComprehension(First, LoopVar, Source, Cond)
                );
            }

            while (!Tok.is(Token::r_braket) && !Tok.is(Token::eoi)) {
                ArrayInitializer.push_back(First);
                if (Tok.is(Token::comma)) {
                    advance();
                    First = parseExpr();
                }
                else break;
            }

            if (!Tok.is(Token::r_braket))
            {
                std::cerr << "Expected ']', got '" << Tok.getText().str() << "'\n";
                advance();
            }
            advance();
        }

        return new Declaration(VarName, ArrayInitializer);
    }
    std::cerr << "Expected 'var' or 'array', got '" << Tok.getText().str() << "'\n";
    advance();
}

Assignment *Parser::parseAssign()
{
    TRACE_FUNC_TOKEN(); 
        Expr *E;
        Final *F;
        Final *F2;
        Final *F3;
        Assignment::AssignKind AK;

        if (Tok.is(Token::KW_ADD))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr){
                std::cerr << "Expected 'F1', skipping token '" << Tok.getText().str() << "'\n";
            }

            F2 = (Final *)(parseFinal());
            if (F2 == nullptr){
                std::cerr << "Expected 'F2', skipping token '" << Tok.getText().str() << "'\n";
            }

            F3 = (Final *)(parseFinal());
            if (F3 == nullptr){
                std::cerr << "Expected 'F3', skipping token '" << Tok.getText().str() << "'\n";
            }

            return new Assignment(F, F2, F3, Assignment::ADD_Assign);
        }
        else if (Tok.is(Token::KW_SUB))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) {
                std::cerr << "Expected 'F1', skipping token '" << Tok.getText().str() << "'\n";
            }
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr) {
                std::cerr << "Expected 'F2', skipping token '" << Tok.getText().str() << "'\n";
            }
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr){
                std::cerr << "Expected 'F3', skipping token '" << Tok.getText().str() << "'\n";
            }
            return new Assignment(F, F2, F3, Assignment::SUB_Assign);
        }
        else if (Tok.is(Token::KW_MUL))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr){
                std::cerr << "Expected 'F1', skipping token '" << Tok.getText().str() << "'\n";
            }
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr){
                std::cerr << "Expected 'F2', skipping token '" << Tok.getText().str() << "'\n";
            }
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr) {
                std::cerr << "Expected 'F3', skipping token '" << Tok.getText().str() << "'\n";
            }
            return new Assignment(F, F2, F3, Assignment::MUL_Assign);
        }
        else if (Tok.is(Token::KW_DIV))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr){
                std::cerr << "Expected 'F1', skipping token '" << Tok.getText().str() << "'\n";
            }
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr){
                std::cerr << "Expected 'F2', skipping token '" << Tok.getText().str() << "'\n";
            }
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr){
                std::cerr << "Expected 'F3', skipping token '" << Tok.getText().str() << "'\n";
            }
            return new Assignment(F, F2, F3, Assignment::DIV_Assign);
        }
        else if (Tok.is(Token::KW_MOD))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr){
                std::cerr << "Expected 'F1', skipping token '" << Tok.getText().str() << "'\n";
            }
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr){
                std::cerr << "Expected 'F2', skipping token '" << Tok.getText().str() << "'\n";
            }
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr){
                std::cerr << "Expected 'F3', skipping token '" << Tok.getText().str() << "'\n";
            }
            return new Assignment(F, F2, F3, Assignment::MOD_Assign);
        }
        else if (Tok.is(Token::KW_INC))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr){
                std::cerr << "Expected 'F1', skipping token '" << Tok.getText().str() << "'\n";
            }
            return new Assignment(F, Assignment::INC_Assign);
        }
        else if (Tok.is(Token::KW_DEC))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr){
                std::cerr << "Expected 'F1', skipping token '" << Tok.getText().str() << "'\n";
            }
            return new Assignment(F, Assignment::DEC_Assign);
        }
        else if (Tok.is(Token::KW_PLE))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr){
                std::cerr << "Expected 'F1', skipping token '" << Tok.getText().str() << "'\n";
            }
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr){
                std::cerr << "Expected 'F2', skipping token '" << Tok.getText().str() << "'\n";
            }
            return new Assignment(F, F2, Assignment::PLE_Assign);
        }
        else if (Tok.is(Token::KW_MIE))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr){
                std::cerr << "Expected 'F1', skipping token '" << Tok.getText().str() << "'\n";
            }
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr){
                std::cerr << "Expected 'F2', skipping token '" << Tok.getText().str() << "'\n";
            }
            return new Assignment(F, F2, Assignment::MIE_Assign);
        }
        else if (Tok.is(Token::KW_AND))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr){
                std::cerr << "Expected 'F1', skipping token '" << Tok.getText().str() << "'\n";
            }
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr){
                std::cerr << "Expected 'F2', skipping token '" << Tok.getText().str() << "'\n";
            }
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr){
                std::cerr << "Expected 'F3', skipping token '" << Tok.getText().str() << "'\n";
            }
            return new Assignment(F, F2, F3, Assignment::AND_Assign);
        }
        else if (Tok.is(Token::KW_OR))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr){
                std::cerr << "Expected 'Final1', skipping token '" << Tok.getText().str() << "'\n";
            }
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr){
                std::cerr << "Expected 'Final2', skipping token '" << Tok.getText().str() << "'\n";
            }
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr){
                std::cerr << "Expected 'Final3', skipping token '" << Tok.getText().str() << "'\n";
            }
            return new Assignment(F, F2, F3, Assignment::OR_Assign);
        }

        F = (Final *)(parseFinal());
        if (F == nullptr)
        {
            std::cerr << "Expected 'Final', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

        if (Tok.is(Token::assign))
        {
            AK = Assignment::Assign;
        }
        else
        {
            std::cerr << "Expected '=', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        advance();

        if (Tok.is(Token::l_braket))
        {
            advance(); // consume '['
            if (Tok.is(Token::KW_for))
            {
                advance();
                if (!Tok.is(Token::ident)) {
                    std::cerr << "Expected 'identifier', got '" << Tok.getText().str() << "'\n";
                    advance();
                }
                Final* LoopVar = new Final(Final::Ident, Tok.getText());
                advance();

                if (!Tok.is(Token::KW_in)) 
                {
                    std::cerr << "Expected 'in', got '" << Tok.getText().str() << "'\n";
                    advance();
                }
                advance();

                Expr* Source = parseExpr();
                Logic* Cond = nullptr;

                if (Tok.is(Token::KW_if)) {
                    advance();
                    Cond = parseLogic();
                }else{
                    std::cerr << "Expected 'if', got '" << Tok.getText().str() << "'\n";
                    advance();
                }

                if (!Tok.is(Token::r_braket))
                {
                    std::cerr << "Expected ']', got '" << Tok.getText().str() << "'\n";
                    advance();
                }
                advance();

                return new Assignment(
                        VarName,
                        Declaration::Type::Array,
                        new RangeComprehension(First, LoopVar, Source, Cond)
                );
            }

            while (!Tok.is(Token::r_braket) && !Tok.is(Token::eoi)) {
                ArrayInitializer.push_back(First);
                if (Tok.is(Token::comma)) {
                    advance();
                    First = parseExpr();
                }
                else break;
            }

            if (!Tok.is(Token::r_braket))
            {
                std::cerr << "Expected ']', got '" << Tok.getText().str() << "'\n";
                advance();
            }
            advance();
            return new Assignment(VarName, ArrayInitializer);
        }

        Expr* First = parseExpr();
        E = parseExpr();
        if(E){
            return new Assignment(F, E, AK);
        }
        else{
            std::cerr << "Expected 'Assignment', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

        std::cerr << "Unexpected2, skipping token '" << Tok.getText().str() << "'\n";
        advance(); //**
}

Expr *Parser::parseExpr()
{
    TRACE_FUNC_TOKEN(); 
        Expr *Left = parseTerm();
        if (Tok.is(Token::KW_for) || Tok.is(Token::KW_in) || Tok.is(Token::KW_if) || Tok.is(Token::r_braket))
            return Left;
        if (Left == nullptr)
        {
            std::cerr << "Expected 'Left', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**

        }
        
        while (Tok.isOneOf(Token::plus, Token::minus))
        {
            BinaryOp::Operator Op;
            if (Tok.is(Token::plus))
                Op = BinaryOp::Plus;
            else if (Tok.is(Token::minus))
                Op = BinaryOp::Minus;
            else {
                std::cerr << "Unexpected3, skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Expr *Right = parseTerm();
            if (Right == nullptr)
            {
                std::cerr << "Expected 'Right', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
                break;
            }
            Left = new BinaryOp(Op, Left, Right);
        }
        return Left;
}

Expr *Parser::parseTerm()
{
    TRACE_FUNC_TOKEN(); 
        Expr *Left = parseFactor();
        if (Left == nullptr)
        {
            std::cerr << "Expected 'Left', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        while (Tok.isOneOf(Token::star, Token::mod, Token::slash))
        {
            BinaryOp::Operator Op;
            if (Tok.is(Token::star))
                Op = BinaryOp::Mul;
            else if (Tok.is(Token::slash))
                Op = BinaryOp::Div;
            else if (Tok.is(Token::mod))
                Op = BinaryOp::Mod;
            else {
                std::cerr << "Unexpected4 , skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Expr *Right = parseFactor();
            if (Right == nullptr)
            {
                std::cerr << "Expected 'Right', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
                break;
            }
            Left = new BinaryOp(Op, Left, Right);
        }
        return Left;
}

Expr *Parser::parseFactor()
{
    TRACE_FUNC_TOKEN(); 
        Expr *Left = parseFinal();
        if (Left == nullptr)
        {
            std::cerr << "Expected 'Left', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        while (Tok.is(Token::exp)) { // '^'
            advance();
            Expr* Right = parseFactor();
            if (!Right){
                std::cerr << "Expected 'Right', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
                break;
            }
            Left = new BinaryOp(BinaryOp::Exp, Left, Right);
        }
        return Left;
}

Expr* Parser::parseFinal()
{
    TRACE_FUNC_TOKEN();
    Expr* core = nullptr;

    if (Tok.is(Token::KW_for) || Tok.is(Token::KW_in) || Tok.is(Token::KW_if) || Tok.is(Token::r_braket)) {
        return nullptr;  
    }

    // 1) prefix ++ / --
    Final::ValueKind prefix = Final::None;
    if (Tok.is(Token::plus_plus)) {
        prefix = Final::PrefixPlusPlus;
        advance();
    } else if (Tok.is(Token::minus_minus)) {
        prefix = Final::PrefixMinusMinus;
        advance();
    }

    // 2) other
    if (Tok.is(Token::number_int)) {
        core = new Final(Final::NumberInt, Tok.getText());
        advance();
    }
    else if (Tok.is(Token::number_float)) {
        core = new Final(Final::NumberFloat, Tok.getText());
        advance();
    }
    else if (Tok.is(Token::KW_true) || Tok.is(Token::KW_false)) {
        core = new Final(Final::Boolean, Tok.getText());
        advance();
    }
    else if (Tok.is(Token::l_paren)) {
        advance();
        core = parseExpr();
        if (!consume(Token::r_paren)){
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
        core = new Final(core);
    }
    else if (Tok.isOneOf(Token::KW_abs, Token::KW_to_int,
                         Token::KW_to_float, Token::KW_to_bool))
    {
        core = parseMathFunc();
    }
    else if (Tok.isOneOf(Token::KW_length, Token::KW_max,
                         Token::KW_index, Token::KW_find,
                         Token::l_braket))
    {
        core = parseArrayFunc();
    }
    else if (Tok.is(Token::ident))
    {
        core = parseIdentifierC();
    }
    else {
        std::cerr << "Unexpected5, skipping token '" << Tok.getText().str() << "'\n";
        advance(); //**
    }

    // 3) postfix ++ / --
    Final::ValueKind postfix = Final::None;
    if (Tok.is(Token::plus_plus)) {
        postfix = Final::PostfixPlusPlus;
        advance();
    } else if (Tok.is(Token::minus_minus)) {
        postfix = Final::PostfixMinusMinus;
        advance();
    }

    // 4) prefix/core/postfix
    if (prefix != Final::None) {
        return new Final(prefix, core);
    }
    if (postfix != Final::None) {
        return new Final(postfix, core);
    }
    
    return core;
}

Expr* Parser::parseIdentifierC()
{
    TRACE_FUNC_TOKEN(); 
        if (!Tok.is(Token::ident)){
                std::cerr << "Expected 'identifier', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }

        llvm::StringRef Name = Tok.getText();
        advance(); // consume identifier

        if (Tok.is(Token::l_braket)) {
            advance(); // consume '['
            Expr* idx = parseExpr();
            if (!idx || !Tok.is(Token::r_braket)){
                std::cerr << "Expected ']', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if(Tok.is(Token::r_braket)) advance(); // consume '[' 
            return new ArrayIteration(Name, idx);
        }

        return new Final(Final::Ident, Name);
}

Logic* Parser::parseComparison()
{
    TRACE_FUNC_TOKEN(); 
        if (Tok.is(Token::l_paren)) {

            advance();  // '('
            Logic* innerLogic = parseLogic();
            if (innerLogic && Tok.is(Token::r_paren)) {
                advance();
                return innerLogic;
            }

            Expr* innerExpr = parseExpr();
            if (!innerExpr){
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }


            if (!Tok.is(Token::r_paren)){
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            return new Comparison(innerExpr);  // Expr-based condition
        }


        Expr* Left = parseExpr();
        if (!Left) {
            std::cerr << "Expected 'Left', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        if (!Tok.isOneOf(Token::eq, Token::neq, Token::gt, Token::lt, Token::gte, Token::lte)) {
            return new Comparison(Left); 
        }
        Comparison::Operator Op;

        switch (Tok.getKind()) {
            case Token::eq:  Op = Comparison::Equal; break;
            case Token::neq: Op = Comparison::Not_equal; break;
            case Token::gt:  Op = Comparison::Greater; break;
            case Token::lt:  Op = Comparison::Less; break;
            case Token::gte: Op = Comparison::Greater_equal; break;
            case Token::lte: Op = Comparison::Less_equal; break;
            default: return new Comparison(Left);
        }

        advance(); // consume operator

        Expr* Right = parseExpr();
        if (!Right) {
            std::cerr << "Expected 'Right', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

        return new Comparison(Left, Right, Op);
}

Logic* Parser::parseLogic()
{
    TRACE_FUNC_TOKEN(); 
        Logic *Left = parseComparison();
        if (Left == nullptr)
        {
            std::cerr << "Expected 'Left', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        if (!Tok.isOneOf(Token::KW_and, Token::KW_or))
            return Left;
        while (Tok.isOneOf(Token::KW_and, Token::KW_or))
        {
            LogicalExpr::Operator Op;
            if (Tok.is(Token::KW_and))
                Op = LogicalExpr::And;
            else if (Tok.is(Token::KW_or))
                Op = LogicalExpr::Or;
            advance();

            Logic *Right = parseComparison();
            if (Right == nullptr)
            {
                std::cerr << "Expected 'Right', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }

            Left = new LogicalExpr(Left, Right, Op);
        }
        return Left;
}

AST* Parser::parseStatement()
{
        TRACE_FUNC();
        if (Tok.is(Token::KW_if))       return parseIf();
        if (Tok.is(Token::KW_for))      return parseFor();
        if (Tok.is(Token::KW_foreach))  return parseForeach();
        if (Tok.is(Token::KW_match))  return parseMatch();
        if (Tok.is(Token::KW_print))  return parsePrint();
        if (Tok.is(Token::ident) || Tok.isOneOf(Token::KW_ADD, Token::KW_SUB, Token::KW_MUL, Token::KW_DIV, Token::KW_MOD, Token::KW_INC, Token::KW_DEC, Token::KW_PLE, Token::KW_MIE, Token::KW_AND, Token::KW_OR)) return parseAssign();
        if (Tok.isOneOf(Token::KW_abs, Token::KW_to_int, Token::KW_to_float, Token::KW_to_bool)) return parseMathFunc();
        if (Tok.isOneOf(Token::KW_index, Token::KW_find, Token::KW_length, Token::KW_max, Token::l_braket)) return parseArrayFunc();
        
        std::cerr << "UnExpected6 token '" << Tok.getText().str() << "' in statement, skipping.\n";
        advance();
        return nullptr;
}

STMs* Parser::parseBlock()
{
    TRACE_FUNC_TOKEN();

    // Tok.is '{'
    if (!Tok.is(Token::l_brace)) {
        std::cerr << "Expected '{', got '" << Tok.getText().str() << "', auto-recovering\n";
        return nullptr;
    }

    advance(); // consume '{'

    STMs* block = new STMs();

    while (!Tok.is(Token::r_brace) && !Tok.is(Token::eoi))
    {
        AST* stmt = parseStatement();

        if (stmt)
            block->add(stmt);
        else {
            std::cerr << "Skipping invalid statement near: " 
                        << Tok.getText().str() << "\n";
            advance(); // recovery
        }

        if (Tok.is(Token::semicolon))
            advance();
    }

    if (!Tok.is(Token::r_brace)) {
        std::cerr << "Expected '}' but got '" << Tok.getText().str() << "'\n";
    } else {
        advance(); // consume '}'
    }

    return block;
}

IfStmt* Parser::parseIf()
{
    TRACE_FUNC();

    if (!Tok.is(Token::KW_if)) {
        std::cerr << "Expected 'if', skipping token '" << Tok.getText().str() << "'\n";
        advance();
    }
    advance();

    if (!Tok.is(Token::l_paren)) {
        std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
        advance();
    }
    advance();

    Logic* cond = parseLogic();
    if (!cond) {
        std::cerr << "Failed to parse condition, skipping token '" << Tok.getText().str() << "'\n";
        advance();
    }

    if (!Tok.is(Token::r_paren)) {
        std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
        advance();
    }
    advance();

    STMs* ifBody = parseBlock();
    if (!ifBody) {
        std::cerr << "Failed to parse if body, skipping token '" << Tok.getText().str() << "'\n";
        advance();
    }

    IfStmt* ifstmt = new IfStmt(cond, ifBody);

    while (Tok.is(Token::KW_else_if))
    {
        advance();
        if (!Tok.is(Token::l_paren)) {
            std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
            advance();
        }
        advance();
        Logic* elifCond = parseLogic();
        if (!elifCond) {
            std::cerr << "Failed to parse else-if condition, skipping token '" << Tok.getText().str() << "'\n";
            advance();
        }
        if (!Tok.is(Token::r_paren)) {
            std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
            advance();
        }
        advance();
        STMs* elifBody = parseBlock();
        if (!elifBody) {
            std::cerr << "Failed to parse else-if body, skipping token '" << Tok.getText().str() << "'\n";
            advance();
        }

        ifstmt->addElseIf(new ElseIfStmt(elifCond, elifBody));
    }

    if (Tok.is(Token::KW_else)) {
        advance();
        STMs* elseBody = parseBlock();
        if (!elseBody) {
            std::cerr << "Failed to parse else body, skipping token '" << Tok.getText().str() << "'\n";
            advance();
        }
        ifstmt->setElse(elseBody);
    }

    return ifstmt;
}

ForStmt* Parser::parseFor()
{
    TRACE_FUNC();
    if (!Tok.is(Token::KW_for)){
            std::cerr << "Expected 'for', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

    advance(); // consume 'for'

    if (!Tok.is(Token::l_paren)){
            std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        advance();// consume '('

    Program* init = nullptr;

    if (!Tok.is(Token::semicolon)) {
        // var declaration
        if (Tok.is(Token::KW_int) || Tok.is(Token::KW_float) || Tok.is(Token::KW_bool)) {
            llvm::StringRef name;
            Declaration::Type type;

            if (Tok.is(Token::KW_int)) type = Declaration::Type::Int;
            else if (Tok.is(Token::KW_float)) type = Declaration::Type::Float;
            else if (Tok.is(Token::KW_bool)) type = Declaration::Type::Bool;
            advance(); // consume type

            if (!Tok.is(Token::ident)) {
            std::cerr << "Expected 'identifier', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

            name = Tok.getText();
            advance();

            Expr* initExpr = nullptr;
            if (Tok.is(Token::assign)) {
                advance(); // consume '='
                initExpr = parseExpr();
                if (!initExpr){
                    std::cerr << "Expected '=', skipping token '" << Tok.getText().str() << "'\n";
                    advance(); //**
                }
            }

            if (!Tok.is(Token::semicolon)){
                std::cerr << "Expected ';', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();

            init = new Declaration(name, type, initExpr);
        }
        // array declaration
        else if (Tok.is(Token::KW_array)) {
            advance(); // consume 'array'
            if (!Tok.is(Token::ident)){
                std::cerr << "Expected 'identifier', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }

            llvm::StringRef name = Tok.getText();
            advance();

            std::vector<Expr*> arrayElems;

            if (Tok.is(Token::assign)) {
                advance(); // consume '='
                if (!Tok.is(Token::l_braket)){
                std::cerr << "Expected '[', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();

                while (!Tok.is(Token::r_braket)) {
                    Expr* e = parseExpr();
                    if (!e){
                        std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                        advance(); //**
                    }
                    arrayElems.push_back(e);

                    if (Tok.is(Token::comma)) advance();
                    else break;
                }

                if (!Tok.is(Token::r_braket)){
                    std::cerr << "Expected ']', skipping token '" << Tok.getText().str() << "'\n";
                    advance(); //**
                }
                advance();
            }

            if (!Tok.is(Token::semicolon)){
                std::cerr << "Expected ';', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();

            init = new Declaration(name, arrayElems);
        }
        // assignment (identifier = expr)
        else if (Tok.is(Token::ident)) {
            Final* left = new Final(Final::Ident, Tok.getText());
            advance();

            if (!Tok.is(Token::assign)){
                std::cerr << "Expected '=', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }

            advance(); // consume '='

            Expr* right = parseExpr();
            if (!right){
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }


            if (!Tok.is(Token::semicolon)){
            std::cerr << "Expected ';', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        advance();
        init = new Assignment(left, right, Assignment::Assign);
        }
    }

    Logic* cond = nullptr;
    if (!Tok.is(Token::semicolon)) {
        cond = parseLogic();
        if (!cond){
            std::cerr << "Expected 'Logic', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
    }

    if (!Tok.is(Token::semicolon)){
            std::cerr << "Expected ';', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
    advance(); // consume ';'

    Assignment* update = nullptr;
    if (!Tok.is(Token::r_paren)) {
        Final* left = nullptr;

        if (Tok.is(Token::plus_plus)) {
            left = new Final(Final::Ident, "");
            advance();
            update = new Assignment(left, Assignment::INC_Assign);
        }
        else if (Tok.is(Token::minus_minus)) {
            left = new Final(Final::Ident, "");
            advance();
            update = new Assignment(left, Assignment::DEC_Assign);
        }
        else if (Tok.is(Token::ident)) {
            left = new Final(Final::Ident, Tok.getText());
            advance();

            if (Tok.is(Token::plus_plus)) {
                advance();
                update = new Assignment(left, Assignment::INC_Assign);
            } else if (Tok.is(Token::minus_minus)) {
                advance();
                update = new Assignment(left, Assignment::DEC_Assign);
            } else if (Tok.is(Token::assign)) {
                advance();
                Expr* right = parseExpr(); 
                if (!right){
                    std::cerr << "Expected 'Right', skipping token '" << Tok.getText().str() << "'\n";
                    advance(); //**
                }
                update = new Assignment(left, right, Assignment::Assign);
            } else{
            std::cerr << "UnExpected7, skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

        } else{
            std::cerr << "UnExpected8, skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

    }

    if (!Tok.is(Token::r_paren)){
            std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

    advance(); // consume ')'

    STMs* body = parseBlock();
    if (!body){
            std::cerr << "Expected 'Block', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
    return new ForStmt(init, cond, update, body);
}

ForeachStmt* Parser::parseForeach()
{
    TRACE_FUNC_TOKEN(); 
        if (!Tok.is(Token::KW_foreach)){
                std::cerr << "Expected 'foreach', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }

        advance(); // consume 'foreach'

        // (
        if (!Tok.is(Token::l_paren)){
                std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }

        advance();

        // ident
        if (!Tok.is(Token::ident)){
                std::cerr << "Expected 'identifier', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }


        std::string iter = Tok.getText().str();
        advance();

        // in
        if (!Tok.is(Token::KW_in)){
                std::cerr << "Expected 'in', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }

        advance();

        // ident
        if (!Tok.is(Token::ident)){
                std::cerr << "Expected 'identifier', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }


        std::string arrayName = Tok.getText().str();
        advance();

        // )
        if (!Tok.is(Token::r_paren)){
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }

        advance();

        // block 
        STMs* body = parseBlock();
        if (!body){
                std::cerr << "Expected 'block', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
        return new ForeachStmt(iter, arrayName, body);
}

Expr *Parser::parseMathFunc()
{
    TRACE_FUNC_TOKEN(); 
        Expr *Arg = nullptr;

        if (Tok.is(Token::KW_to_int))
        {
            advance();
            if (!Tok.is(Token::l_paren)){
                std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Arg = parseExpr();
            if (!Arg) {
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::r_paren)) {
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            return new ToInt(Arg);
        }
        else if (Tok.is(Token::KW_to_float))
        {
            advance();
            if (!Tok.is(Token::l_paren)) {
                std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Arg = parseExpr();
            if (!Arg) {
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::r_paren)) {
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            return new ToFloat(Arg);
        }
        else if (Tok.is(Token::KW_to_bool))
        {
            advance();
            if (!Tok.is(Token::l_paren)){
                std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Arg = parseExpr();
            if (!Arg){
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::r_paren)){
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            return new ToBool(Arg);
        }
        else if (Tok.is(Token::KW_abs))
        {
            advance();
            if (!Tok.is(Token::l_paren)){
                std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Arg = parseExpr();
            if (!Arg){
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::r_paren)){
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            return new Abs(Arg);
            }else{
                std::cerr << "UnExpected9, skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            std::cerr << "UnExpected10, skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
}

Expr *Parser::parseArrayFunc()
{
    TRACE_FUNC_TOKEN(); 
        Expr *Arr = nullptr;
        Expr *Pos = nullptr;
        Logic *Cond = nullptr;
        Final *LoopVar = nullptr;
        Expr *GenExpr = nullptr;

        if (Tok.is(Token::KW_length))
        {
            advance();
            if (!Tok.is(Token::l_paren)) {
                std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Arr = parseExpr();
            if (!Arr) {
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::r_paren)) {
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            return new Length(Arr);
        }
        else if (Tok.is(Token::KW_max))
        {
            advance();
            if (!Tok.is(Token::l_paren)) {
                std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Arr = parseExpr();
            if (!Arr) {
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::r_paren)) {
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            return new Max(Arr);
        }
        else if (Tok.is(Token::KW_index))
        {
            advance();
            if (!Tok.is(Token::l_paren)) {
                std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Arr = parseExpr();
            if (!Arr) {
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::comma)) {
                std::cerr << "Expected ',', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Pos = parseExpr();
            if (!Pos) {
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::r_paren)){
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            return new Index(Arr, Pos);
        }
        else if (Tok.is(Token::KW_find))
        {
            advance();
            if (!Tok.is(Token::l_paren)) {
                std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Arr = parseExpr();
            if (!Arr) {
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::comma)) {
                std::cerr << "Expected ',', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Cond = parseLogic();
            if (!Cond) {
                std::cerr << "Expected 'Logic', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::r_paren)) {
                std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            return new Find(Arr, Cond);
        }
        else if (Tok.is(Token::l_braket)) // RangeComprehension
        {
            advance();
            GenExpr = parseExpr();
            if (!GenExpr) {
                std::cerr << "Expected 'Expr'', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::KW_for)) {
                std::cerr << "Expected 'For', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            if (!Tok.is(Token::ident)) {
                std::cerr << "Expected 'identifier', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            llvm::StringRef Name = Tok.getText();
            advance();
            LoopVar = new Final(Final::Ident, Name);
            if (!LoopVar) {
                std::cerr << "Expected 'Final', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (!Tok.is(Token::KW_in)) {
                std::cerr << "Expected 'in', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            Arr = parseExpr();
            if (!Arr) {
                std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            if (Tok.is(Token::KW_if))
            {
                std::cerr << "Expected 'If', skipping token '" << Tok.getText().str() << "'\n";
                advance();
                Cond = parseLogic();
                if (!Cond) {
                    std::cerr << "Expected 'Logic', skipping token '" << Tok.getText().str() << "'\n";
                    advance(); //**
                }
            }

            if (!Tok.is(Token::r_braket)) {
                std::cerr << "Expected '[', skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }
            advance();
            return new RangeComprehension(GenExpr, LoopVar, Arr, Cond);
        } else {
                std::cerr << "UnExpected11, skipping token '" << Tok.getText().str() << "'\n";
                advance(); //**
            }

            std::cerr << "UnExpected12, skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
}

PrintStmt *Parser::parsePrint()
{
    TRACE_FUNC();
        if (!Tok.is(Token::KW_print)){
            std::cerr << "Expected 'print', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        advance();

        if (!Tok.is(Token::l_paren)){
            std::cerr << "Expected '(', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        advance();

        Expr* E = parseExpr();
        if (!E){
            std::cerr << "Expected 'parserExpr', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

        if (!Tok.is(Token::r_paren)){
            std::cerr << "Expected ')', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        advance();

        if (!Tok.is(Token::semicolon)){
            std::cerr << "Expected ';', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        advance();
        return new PrintStmt(E);
}

MatchStmt* Parser::parseMatch()
{
    TRACE_FUNC();
    if (!Tok.is(Token::KW_match)){
        std::cerr << "Expected 'match', skipping token '" << Tok.getText().str() << "'\n";
        advance(); //**
    }
    advance(); // consume 'match'

    Expr* MatchExpr = parseExpr(); 
    if (!MatchExpr){
        std::cerr << "Expected 'Expr', skipping token '" << Tok.getText().str() << "'\n";
        advance(); //**
    }


    if (!Tok.is(Token::l_brace)){
        std::cerr << "Expected '[', skipping token '" << Tok.getText().str() << "'\n";
        advance(); //**
    }
    advance(); // consume '{'

    llvm::SmallVector<CaseStmt*, 8> Cases;

    while (Tok.is(Token::KW_case)) {
        advance(); // consume 'case'

        Expr* CaseValue = parseExpr(); // expr
        if (!CaseValue){
            std::cerr << "Expected 'Case', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

        if (!Tok.is(Token::arrow)){
            std::cerr << "Expected '->', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

        advance(); // consume '->'

        AST* Body = parseStatement();
        if (!Body){
            std::cerr << "Expected 'Body', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }
        Cases.push_back(new CaseStmt(CaseValue, Body));

        if (!Tok.is(Token::comma)){
            std::cerr << "Expected ',', skipping token '" << Tok.getText().str() << "'\n";
            advance(); //**
        }

        advance();
    }

    if (!Tok.is(Token::r_brace)){
        std::cerr << "Expected ']', skipping token '" << Tok.getText().str() << "'\n";
        advance(); //**
    }
    advance(); // consume '}'

    return new MatchStmt(MatchExpr, Cases);
}
