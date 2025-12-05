#include "Parser.h"
#include <chrono>
#include <iostream>
#include <string>

class Timer {
public:
Timer(const std::string& name) : Name(name), Start(std::chrono::high_resolution_clock::now()) {}
~Timer() {
auto End = std::chrono::high_resolution_clock::now();
auto Duration = std::chrono::duration_cast<std::chrono::microseconds>(End - Start).count();
std::cout << "[TIMER] " << Name << " took " << Duration << " us\n";
}
private:
std::string Name;
std::chrono::high_resolution_clock::time_point Start;
};

#define TIME_TRACK(expr) ([&]() { \
    Timer timer(#expr); \
    return (expr); \
}())


bool haveElse;

// main point is that the whole input has been consumed
Program *Parser::parse()
{
    return TIME_TRACK(([&]() -> Program* {
        Program *Res = parseProgram();
        return Res;
    }()));
}

Program *Parser::parseProgram()
{
    return TIME_TRACK(([&]() -> Program* {
        llvm::SmallVector<AST *> data;
        
        while (!Tok.is(Token::eoi))
        {
            haveElse = true;
            switch (Tok.getKind())
            {
            case Token::KW_var:{
                Declaration *d;
                d = parseDec();
                if (d)
                    data.push_back(d);
                else {
                    return nullptr;
                }
                break;}
            case Token::ident:{
                Assignment *a;
                a = parseAssign();
                if (!Tok.is(Token::semicolon))
                {
                    error();
                    return nullptr;
                }
                if (a)
                    data.push_back(a);
                else {
                    return nullptr;
                }
                break;}
            //Hanie
            case Token::KW_if:{
                IfStmt *i;
                i = parseIf();
                if (i)
                    data.push_back(i);
                else {
                    return nullptr;
                }
                break;}
            case Token::KW_for:{
                ForStmt *F = parseFor();
                if (F) data.push_back(F);
                else return nullptr;
                break;}
            case Token::KW_foreach:{
                ForeachStmt *fe = parseForeach();
                if (fe) data.push_back(fe);
                else return nullptr;
                break;}
            //Hanie
            //reza
            case Token::KW_print:{
                PrintStmt *p = parsePrint();
                if (p) data.push_back(p);
                else return nullptr;
                break;}
            case Token::KW_match:{
                MatchStmt *m = parseMatch();
                if (m) data.push_back(m);
                else return nullptr;
                break;}
            //reza
            //Hana
            case Token::KW_to_int:{
                Expr *Res = parseMathFunc();
                if (Res) data.push_back(Res);
                else return nullptr;
                break;}
            case Token::KW_to_float:{
                Expr *Res = parseMathFunc();
                if (Res) data.push_back(Res);
                else return nullptr;
                break;}
            case Token::KW_to_bool:{
                Expr *Res = parseMathFunc();
                if (Res) data.push_back(Res);
                else return nullptr;
                break;}
            case Token::KW_abs:{
                Expr *Res = parseMathFunc();
                if (Res) data.push_back(Res);
                else return nullptr;
                break;}
            case Token::KW_length: { 
                Expr *Res = parseArrayFunc();
                if (Res) data.push_back(Res);
                else return nullptr;
                break;}
            case Token::KW_max: { 
                Expr *Res = parseArrayFunc();
                if (Res) data.push_back(Res);
                else return nullptr;
                break;}
            case Token::KW_index: { 
                Expr *Res = parseArrayFunc();
                if (Res) data.push_back(Res);
                else return nullptr;
                break;}
            case Token::KW_find:{ 
                Expr *Res = parseArrayFunc();
                if (Res) data.push_back(Res);
                else return nullptr;
                break;}
            case Token::l_braket:{ // Range Comprehensions
                Expr *Res = parseArrayFunc();
                if (Res) data.push_back(Res);
                else return nullptr;
                break;}
            //Hana
            default:{
                error();
                return nullptr;
                break;}
            }
            if(haveElse){
                advance();
            }
        }
        return new Program(data);
    }()));
    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Declaration* Parser::parseDec()
{
    return TIME_TRACK(([&]() -> Declaration* {
        Declaration::Type VarType;
        llvm::StringRef VarName;
        Expr* Initializer = nullptr;
        std::vector<Expr*> ArrayInitializer;

        if (Tok.is(Token::KW_var)) 
        {
            advance();
            if (expect(Token::ident)) 
                return nullptr; // consume 'var'
            VarName = Tok.getText();
            advance(); // consume identifier

            if (!(Tok.is(Token::KW_int) || Tok.is(Token::KW_float) || Tok.is(Token::KW_bool)))
                return nullptr;


            if (Tok.is(Token::KW_int)) VarType = Declaration::Type::Int;
            else if (Tok.is(Token::KW_float)) VarType = Declaration::Type::Float;
            else if (Tok.is(Token::KW_bool)) VarType = Declaration::Type::Bool;
            else return nullptr;

            advance();

            if (Tok.is(Token::assign)) {
                advance(); // consume '='
                Initializer = parseExpr();
                if (!Initializer) return nullptr;
            }

            if (expect(Token::semicolon)) return nullptr;
            advance(); // consume ';'

            return new Declaration(VarName, VarType, Initializer);
        }
        else if (Tok.is(Token::KW_array))
        {
            VarType = Declaration::Type::Array;
            advance(); // consume 'array'

            if (expect(Token::ident)) return nullptr;
            VarName = Tok.getText();
            advance(); // consume identifier

            if (Tok.is(Token::assign)) {
                advance(); // consume '='
                if (!Tok.is(Token::l_braket)) return nullptr; 
                advance(); // consume '['

                do {
                    Expr* E = parseExpr();
                    if (!E) return nullptr;
                    ArrayInitializer.push_back(E);

                    if (Tok.is(Token::comma)) advance(); // consume ','
                    else break;
                } while (!Tok.is(Token::r_braket));

                if (!Tok.is(Token::r_braket)) return nullptr;
                advance(); // consume ']'
            }
        }

            if (expect(Token::semicolon)) return nullptr;
            advance(); // consume ';'

            return new Declaration(VarName, ArrayInitializer);
        }()));

    _error:
    while (Tok.getKind() != Token::eoi) 
        advance();
    return nullptr;
}

Assignment *Parser::parseAssign()
{
    return TIME_TRACK(([&]() -> Assignment* {
        Expr *E;
        Final *F;
        Final *F2;
        Final *F3;
        Assignment::AssignKind AK;

        //reza: check for special assignment commands first
        if (Tok.is(Token::KW_ADD))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr) return nullptr;
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr) return nullptr;
            return new Assignment(F, F2, F3, Assignment::ADD_Assign);
        }
        else if (Tok.is(Token::KW_SUB))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr) return nullptr;
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr) return nullptr;
            return new Assignment(F, F2, F3, Assignment::SUB_Assign);
        }
        else if (Tok.is(Token::KW_MUL))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr) return nullptr;
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr) return nullptr;
            return new Assignment(F, F2, F3, Assignment::MUL_Assign);
        }
        else if (Tok.is(Token::KW_DIV))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr) return nullptr;
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr) return nullptr;
            return new Assignment(F, F2, F3, Assignment::DIV_Assign);
        }
        else if (Tok.is(Token::KW_MOD))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr) return nullptr;
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr) return nullptr;
            return new Assignment(F, F2, F3, Assignment::MOD_Assign);
        }
        else if (Tok.is(Token::KW_INC))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            return new Assignment(F, Assignment::INC_Assign);
        }
        else if (Tok.is(Token::KW_DEC))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            return new Assignment(F, Assignment::DEC_Assign);
        }
        else if (Tok.is(Token::KW_PLE))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr) return nullptr;
            return new Assignment(F, F2, Assignment::PLE_Assign);
        }
        else if (Tok.is(Token::KW_MIE))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr) return nullptr;
            return new Assignment(F, F2, Assignment::MIE_Assign);
        }
        else if (Tok.is(Token::KW_AND))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr) return nullptr;
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr) return nullptr;
            return new Assignment(F, F2, F3, Assignment::AND_Assign);
        }
        else if (Tok.is(Token::KW_OR))
        {
            advance();
            F = (Final *)(parseFinal());
            if (F == nullptr) return nullptr;
            F2 = (Final *)(parseFinal());
            if (F2 == nullptr) return nullptr;
            F3 = (Final *)(parseFinal());
            if (F3 == nullptr) return nullptr;
            return new Assignment(F, F2, F3, Assignment::OR_Assign);
        }
        //reza

        F = (Final *)(parseFinal());
        if (F == nullptr)
        {
            return nullptr;
        }

        if (Tok.is(Token::assign))
        {
            AK = Assignment::Assign;
        }
        else
        {
            return nullptr;
        }
        advance();
        E = parseExpr();
        if(E){
            return new Assignment(F, E, AK);
        }
        else{
            return nullptr;
        }
    }()));

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Expr *Parser::parseExpr()
{
    return TIME_TRACK(([&]() -> Expr* {
        Expr *Left = parseTerm();
        if (Left == nullptr)
        {
            return nullptr;
        }
        
        while (Tok.isOneOf(Token::plus, Token::minus))
        {
            BinaryOp::Operator Op;
            if (Tok.is(Token::plus))
                Op = BinaryOp::Plus;
            else if (Tok.is(Token::minus))
                Op = BinaryOp::Minus;
            else {
                error();
                return nullptr;
            }
            advance();
            Expr *Right = parseTerm();
            if (Right == nullptr)
            {
                return nullptr;
            }
            Left = new BinaryOp(Op, Left, Right);
        }
        return Left;
    }()));

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Expr *Parser::parseTerm()
{
    return TIME_TRACK(([&]() -> Expr* {
        Expr *Left = parseFactor();
        if (Left == nullptr)
        {
            return nullptr;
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
                error();
                return nullptr;
            }
            advance();
            Expr *Right = parseFactor();
            if (Right == nullptr)
            {
                return nullptr;
            }
            Left = new BinaryOp(Op, Left, Right);
        }
        return Left;
    }()));

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Expr *Parser::parseFactor()
{
    return TIME_TRACK(([&]() -> Expr* {
        Expr *Left = parseUnaryOp();
        if (Left == nullptr)
        {
            return nullptr;
        }
        while (Tok.is(Token::exp)) { // '^'
            advance();
            Expr* Right = parseFactor();
            if (!Right) return nullptr;

            Left = new BinaryOp(BinaryOp::Exp, Left, Right);
        }

        return Left;
    }()));
    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Expr* Parser::parseUnaryOp()
{
    return TIME_TRACK(([&]() -> Expr* {
        if (Tok.is(Token::plus_plus) || Tok.is(Token::minus_minus))
        {
            Token::TokenKind opTok = Tok.getKind();
            advance(); // consume ++ or --

            // expect an identifier (or array iteration) after prefix operator
            if (!Tok.is(Token::ident))
                return nullptr;

            // parseIdentifierC will return Final(Ident) or ArrayIteration
            Expr* id = parseIdentifierC();
            if (!id) return nullptr;

            if (opTok == Token::plus_plus)
                return new UnaryOp(UnaryOp::PreIncrement, id);
            else
                return new UnaryOp(UnaryOp::PreDecrement, id);
        }

        if (Tok.is(Token::ident)) {
            Expr* id = parseIdentifierC();
            if (!id) return nullptr;

            if (Tok.is(Token::plus_plus)) {
                advance();
                return new UnaryOp(UnaryOp::PostIncrement, id);
            }
            else if (Tok.is(Token::minus_minus)) {
                advance();
                return new UnaryOp(UnaryOp::PostDecrement, id);
            }
            else {
                return id;
            }
        }

        return parseFinal();
    }()));

    _error:
        while (!Tok.is(Token::eoi))
            advance();
        return nullptr;
}

Expr* Parser::parseFinal()
{
    return TIME_TRACK(([&]() -> Expr* {
        // 1) number
        if (Tok.is(Token::number_int)) {
            Expr* R = new Final(Final::NumberInt, Tok.getText());
            advance();
            return R;
        }

        if (Tok.is(Token::number_float)) {
            Expr* R = new Final(Final::NumberFloat, Tok.getText());
            advance();
            return R;
        }

        // 2) boolean
        if (Tok.is(Token::KW_true) || Tok.is(Token::KW_false)) {
            Expr* R = new Final(Final::Boolean, Tok.getText());
            advance();
            return R;
        }

        // 3) Parentheses
        if (Tok.is(Token::l_paren)) {
            advance();
            Expr* inside = parseExpr();
            if (!inside) return nullptr;
            if (!consume(Token::r_paren)) return nullptr;
            return new Final(inside);
        }

        // 4) Math and Array functions
        if (Tok.isOneOf(Token::KW_length, Token::KW_max, Token::KW_index, Token::KW_find, Token::l_braket)) // range comp uses '['
        {
            return parseArrayFunc();
        } else if(Tok.isOneOf(Token::KW_abs, Token::KW_to_int, Token::KW_to_float, Token::KW_to_bool)){
            return parseMathFunc();
        }

        // 5) identifier / array iteration
        if (Tok.is(Token::ident)) {
            return parseIdentifierC();
        } else return nullptr;
    }()));
    
    _error:
        while (!Tok.is(Token::eoi))
            advance();
        return nullptr;
}

Expr* Parser::parseIdentifierC()
{
    return TIME_TRACK(([&]() -> Expr* {
        if (!Tok.is(Token::ident)) return nullptr;
        llvm::StringRef Name = Tok.getText();
        advance(); // consume identifier

        if (Tok.is(Token::l_braket)) {
            advance(); // consume '['
            Expr* idx = parseExpr();
            if (!idx || !consume(Token::r_braket)) return nullptr;
            return new ArrayIteration(Name, idx);
        }

        return new Final(Final::Ident, Name);
        }()));
}

Logic* Parser::parseComparison()
{
    return TIME_TRACK(([&]() -> Logic* {
        if (Tok.is(Token::l_paren)) {

            advance();  // '('
            Logic* innerLogic = parseLogic();
            if (innerLogic && Tok.is(Token::r_paren)) {
                advance();
                return innerLogic;
            }

            Expr* innerExpr = parseExpr();
            if (!innerExpr) return nullptr;

            if (!Tok.is(Token::r_paren)) return nullptr;
            advance();
            return new Comparison(innerExpr);  // Expr-based condition
        }


        Expr* Left = parseExpr();
        if (!Left) {
            advance();
            return nullptr;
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
            advance();
            return nullptr;
        }

        return new Comparison(Left, Right, Op);

    }()));
}

Logic* Parser::parseLogic()
{
    return TIME_TRACK(([&]() -> Logic* {
        Logic *Left = parseComparison();
        if (Left == nullptr)
        {
            return nullptr;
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
                return nullptr;
            }

            Left = new LogicalExpr(Left, Right, Op);
        }
        return Left;
    }()));
}


//Hanie
Program* Parser::parseStatement()
{
        return TIME_TRACK(([&]() -> Program* {
        if (Tok.is(Token::KW_if))       return parseIf();
        if (Tok.is(Token::KW_for))      return parseFor();
        if (Tok.is(Token::KW_foreach))  return parseForeach();
        if (Tok.is(Token::KW_match))  return parseMatch();
        if (Tok.is(Token::KW_print))  return parsePrint();
        return parseAssign();
    }()));
}

STMs* Parser::parseBlock()
{
    return TIME_TRACK(([&]() -> STMs* {
        if (!consume(Token::l_brace)) return nullptr;
        advance();

        STMs* block = new STMs();

        while (!Tok.is(Token::r_brace))
        {
            Program* stmt = parseStatement();
            if (!stmt) return nullptr;
            block->add(stmt);

            if (!consume(Token::semicolon)) return nullptr;
            advance();
        }

        advance();
        return block;
    }()));

    _error:
        while (!Tok.is(Token::eoi))
            advance();
        return nullptr;
}

IfStmt* Parser::parseIf()
{
    return TIME_TRACK(([&]() -> IfStmt* {
        if (!consume(Token::KW_if)) return nullptr;
        advance();

        if (!consume(Token::l_paren)) return nullptr;
        std::cout << "parseLogic at token: " << Tok.getText().str() << "\n";
        Logic* cond = parseLogic();
        if (!cond) return nullptr;

        if (!consume(Token::r_paren)) return nullptr;
        advance();

        STMs* ifBody = parseBlock();
        if (!ifBody) return nullptr;

        IfStmt* ifstmt = new IfStmt(cond, ifBody);

        while (Tok.is(Token::KW_else_if))
        {
            advance();

            if (!consume(Token::l_paren)) return nullptr;
            std::cout << "parseLogic at token: " << Tok.getText().str() << "\n";


            Logic* elifCond = parseLogic();
            if (!elifCond) return nullptr;

            if (!consume(Token::r_paren)) return nullptr;
            advance();

            STMs* elifBody = parseBlock();
            if (!elifBody) return nullptr;

            ifstmt->addElseIf(new ElseIfStmt(elifCond, elifBody));
        }

        if (Tok.is(Token::KW_else))
        {
            advance();
            STMs* elseBody = parseBlock();
            if (!elseBody) return nullptr;

            ifstmt->setElse(elseBody);
        }

        return ifstmt;
    }()));

    _error:
        while (!Tok.is(Token::eoi))
            advance();
        return nullptr;
}

ForStmt* Parser::parseFor()
{
    return TIME_TRACK(([&]() -> ForStmt* {
        if (!Tok.is(Token::KW_for))
            return nullptr;
        advance(); // consume 'for'

        if (!consume(Token::l_paren))
            return nullptr;  // consume '('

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

                if (!Tok.is(Token::ident)) 
                    return nullptr;
                name = Tok.getText();
                advance();

                Expr* initExpr = nullptr;
                if (Tok.is(Token::assign)) {
                    advance(); // consume '='
                    initExpr = parseExpr();
                    if (!initExpr) return nullptr;
                }

                if (!consume(Token::semicolon)) return nullptr;
                advance();

                init = new Declaration(name, type, initExpr);
            }
            // array declaration
            else if (Tok.is(Token::KW_array)) {
                advance(); // consume 'array'
                if (!Tok.is(Token::ident)) return nullptr;
                llvm::StringRef name = Tok.getText();
                advance();

                std::vector<Expr*> arrayElems;

                if (Tok.is(Token::assign)) {
                    advance(); // consume '='
                    if (!consume(Token::l_braket)) return nullptr;
                    advance();

                    while (!Tok.is(Token::r_braket)) {
                        Expr* e = parseExpr();
                        if (!e) return nullptr;
                        arrayElems.push_back(e);

                        if (Tok.is(Token::comma)) advance();
                        else break;
                    }

                    if (!consume(Token::r_braket)) return nullptr;
                    advance();
                }

                if (!consume(Token::semicolon)) return nullptr;
                advance();

                init = new Declaration(name, arrayElems);
            }
            // assignment (identifier = expr)
            else if (Tok.is(Token::ident)) {
                Final* left = new Final(Final::Ident, Tok.getText());
                advance();

                if (!Tok.is(Token::assign)) return nullptr;
                advance(); // consume '='

                Expr* right = parseExpr();
                if (!right) return nullptr;

                if (!consume(Token::semicolon)) return nullptr;
                advance();

                init = new Assignment(left, right, Assignment::Assign);
            }
        }

        Logic* cond = nullptr;
        if (!Tok.is(Token::semicolon)) {
            std::cout << "parseLogic at token: " << Tok.getText().str() << "\n";
            advance();
            cond = parseLogic();
            if (!cond) return nullptr;
        }

        if (!consume(Token::semicolon)) return nullptr;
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
                    if (!right) return nullptr;
                    update = new Assignment(left, right, Assignment::Assign);
                } else return nullptr;
            } else return nullptr;
        }

        if (!consume(Token::r_paren)) return nullptr;
        advance(); // consume ')'

        STMs* body = parseBlock();
        if (!body) return nullptr;

        return new ForStmt(init, cond, update, body);
    }()));
    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

ForeachStmt* Parser::parseForeach()
{
    return TIME_TRACK(([&]() -> ForeachStmt* {
        if (!Tok.is(Token::KW_foreach))
            return nullptr;
        advance(); // consume 'foreach'

        // (
        if (!Tok.is(Token::l_paren))
            return nullptr;
        advance();

        // ident
        if (!Tok.is(Token::ident))
            return nullptr;

        std::string iter = Tok.getText().str();
        advance();

        // in
        if (!Tok.is(Token::KW_in))
            return nullptr;
        advance();

        // ident
        if (!Tok.is(Token::ident))
            return nullptr;

        std::string arrayName = Tok.getText().str();
        advance();

        // )
        if (!Tok.is(Token::r_paren))
            return nullptr;
        advance();

        // block 
        STMs* body = parseBlock();
        if (!body)
            return nullptr;

        return new ForeachStmt(iter, arrayName, body);
    }()));
    _error:
        while (!Tok.is(Token::eoi))
            advance();
        return nullptr;
}
//Hanie

//Hana

Expr *Parser::parseMathFunc()
{
    return TIME_TRACK(([&]() -> Expr* {
        Expr *Arg = nullptr;

        if (Tok.is(Token::KW_to_int))
        {
            advance();
            if (!consume(Token::l_paren)) 
                return nullptr;
            Arg = parseExpr();
            if (!Arg) 
                return nullptr;
            if (!consume(Token::r_paren)) 
                return nullptr;
            return new ToInt(Arg);
        }
        else if (Tok.is(Token::KW_to_float))
        {
            advance();
            if (!consume(Token::l_paren)) 
                return nullptr;
            Arg = parseExpr();
            if (!Arg) 
                return nullptr;
            if (!consume(Token::r_paren)) 
                return nullptr;
            return new ToFloat(Arg);
        }
        else if (Tok.is(Token::KW_to_bool))
        {
            advance();
            if (!consume(Token::l_paren)) 
                return nullptr;
            Arg = parseExpr();
            if (!Arg) 
                return nullptr;
            if (!consume(Token::r_paren)) 
                return nullptr;
            return new ToBool(Arg);
        }
        else if (Tok.is(Token::KW_abs))
        {
            advance();
            if (!consume(Token::l_paren)) 
                return nullptr;
            Arg = parseExpr();
            if (!Arg) 
                return nullptr;
            if (!consume(Token::r_paren)) 
                return nullptr;
            return new Abs(Arg);
        }else return nullptr;
    }()));

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Expr *Parser::parseArrayFunc()
{
    return TIME_TRACK(([&]() -> Expr* {
        Expr *Arr = nullptr;
        Expr *Pos = nullptr;
        Logic *Cond = nullptr;
        Final *LoopVar = nullptr;
        Expr *GenExpr = nullptr;

        if (Tok.is(Token::KW_length))
        {
            advance();
            if (!consume(Token::l_paren)) 
                return nullptr;
            Arr = parseExpr();
            if (!Arr) 
                return nullptr;
            if (!consume(Token::r_paren)) 
                return nullptr;
            return new Length(Arr);
        }
        else if (Tok.is(Token::KW_max))
        {
            advance();
            if (!consume(Token::l_paren)) 
                return nullptr;
            Arr = parseExpr();
            if (!Arr) 
                return nullptr;
            if (!consume(Token::r_paren)) 
                return nullptr;
            return new Max(Arr);
        }
        else if (Tok.is(Token::KW_index))
        {
            advance();
            if (!consume(Token::l_paren)) 
                return nullptr;
            Arr = parseExpr();
            if (!Arr) 
                return nullptr;
            if (!consume(Token::comma)) 
                return nullptr;
            Pos = parseExpr();
            if (!Pos) 
                return nullptr;
            if (!consume(Token::r_paren)) 
                return nullptr;
            return new Index(Arr, Pos);
        }
        else if (Tok.is(Token::KW_find))
        {
            std::cout << "parseLogic at token: " << Tok.getText().str() << "\n";
            advance();
            if (!consume(Token::l_paren)) 
                return nullptr;
            Arr = parseExpr();
            if (!Arr) 
                return nullptr;
            if (!consume(Token::comma)) 
                return nullptr;

            Cond = parseLogic();
            if (!Cond) 
                return nullptr;
            if (!consume(Token::r_paren)) 
                return nullptr;
            return new Find(Arr, Cond);
        }
        else if (Tok.is(Token::l_braket)) // RangeComprehension
        {
            advance();
            GenExpr = parseExpr();
            if (!GenExpr) 
                return nullptr;
            if (!consume(Token::KW_for)) 
                return nullptr;
            if (!Tok.is(Token::ident)) return nullptr;
            llvm::StringRef Name = Tok.getText();
            advance();
            LoopVar = new Final(Final::Ident, Name);
            if (!LoopVar) 
                return nullptr;
            if (!consume(Token::KW_in)) 
                return nullptr;
            Arr = parseExpr();
            if (!Arr) 
                return nullptr;

            if (Tok.is(Token::KW_if))
            {
                std::cout << "parseLogic at token: " << Tok.getText().str() << "\n";
                advance();

                Cond = parseLogic();
                if (!Cond) 
                    return nullptr;
            }

            if (!consume(Token::r_braket)) 
                return nullptr;
            return new RangeComprehension(GenExpr, LoopVar, Arr, Cond);
        } else return nullptr;
    }()));

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

//Hana

//reza
PrintStmt *Parser::parsePrint()
{
    return TIME_TRACK(([&]() -> PrintStmt* {
        if (!expect(Token::KW_print))
            return nullptr;
        advance();

        if (!consume(Token::l_paren))
            return nullptr;
        std::cout << "parseLogic at token: " << Tok.getText().str() << "\n";

        Expr* E = parseExpr();
        if (!E)
            return nullptr;

        if (!expect(Token::r_paren))
            return nullptr;
        advance();

        if (!expect(Token::semicolon))
            return nullptr;
        advance();

        return new PrintStmt(E);
    }()));
    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

MatchStmt* Parser::parseMatch()
{
    return TIME_TRACK(([&]() -> MatchStmt* {
    if (!expect(Token::KW_match)) return nullptr;
    advance(); // consume 'match'

        Expr* MatchExpr = parseExpr(); 
        if (!MatchExpr) return nullptr;

        if (!consume(Token::l_brace)) return nullptr;
        advance(); // consume '{'

        llvm::SmallVector<CaseStmt*, 8> Cases;

        while (Tok.is(Token::KW_case)) {
            advance(); // consume 'case'

            Expr* CaseValue = parseExpr(); // expr
            if (!CaseValue) return nullptr;

            if (!consume(Token::arrow)) return nullptr;
            advance(); // consume '->'

            Program* Body = parseStatement();
            if (!Body) return nullptr;

            Cases.push_back(new CaseStmt(CaseValue, Body));

            if (!consume(Token::comma)) return nullptr;
            advance();
        }

        if (!consume(Token::r_brace)) return nullptr;
        advance(); // consume '}'

        return new MatchStmt(MatchExpr, Cases);
    }()));

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

//reza