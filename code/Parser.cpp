#include "Parser.h"

bool haveElse;

// main point is that the whole input has been consumed
Program *Parser::parse()
{
    Program *Res = parseProgram();
    return Res;
}

Program *Parser::parseProgram()
{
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
                goto _error;
            }
            break;}
        case Token::ident:{
            Assignment *a;
            a = parseAssign();
            if (!Tok.is(Token::semicolon))
            {
                error();
                goto _error;
            }
            if (a)
                data.push_back(a);
            else {
                goto _error;
            }
            break;}
        //Hanie
        case Token::KW_if:{
            IfStmt *i;
            i = parseIf();
            if (i)
                data.push_back(i);
            else {
                goto _error;
            }
            break;}
        case Token::KW_for:{
            ForStmt *F = parseFor();
            if (F) data.push_back(F);
            else goto _error;
            break;}
        case Token::KW_foreach:{
            ForeachStmt *fe = parseForeach();
            if (fe) data.push_back(fe);
            else goto _error;
            break;}
        //Hanie
        //reza
        case Token::KW_print:{
            PrintStmt *p = parsePrint();
            if (p) data.push_back(p);
            else goto _error;
            break;}
        case Token::KW_match:{
            MatchStmt *m = parseMatch();
            if (m) data.push_back(m);
            else goto _error;
            break;}
        //reza
        //Hana
        case Token::KW_to_int:{
            Expr *Res = parseMathFunc();
            if (Res) data.push_back(Res);
            else goto _error;
            break;}
        case Token::KW_to_float:{
            Expr *Res = parseMathFunc();
            if (Res) data.push_back(Res);
            else goto _error;
            break;}
        case Token::KW_to_bool:{
            Expr *Res = parseMathFunc();
            if (Res) data.push_back(Res);
            else goto _error;
            break;}
        case Token::KW_abs:{
            Expr *Res = parseMathFunc();
            if (Res) data.push_back(Res);
            else goto _error;
            break;}
        case Token::KW_length: { 
            Expr *Res = parseArrayFunc();
            if (Res) data.push_back(Res);
            else goto _error;
            break;}
        case Token::KW_max: { 
            Expr *Res = parseArrayFunc();
            if (Res) data.push_back(Res);
            else goto _error;
            break;}
        case Token::KW_index: { 
            Expr *Res = parseArrayFunc();
            if (Res) data.push_back(Res);
            else goto _error;
            break;}
        case Token::KW_find:{ 
            Expr *Res = parseArrayFunc();
            if (Res) data.push_back(Res);
            else goto _error;
            break;}
        case Token::l_braket:{ // Range Comprehensions
            Expr *Res = parseArrayFunc();
            if (Res) data.push_back(Res);
            else goto _error;
            break;}
        //Hana
        default:{
            error();
            goto _error;
            break;}
        }
        if(haveElse){
            advance();
        }
    }
    return new Program(data);
    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Declaration* Parser::parseDec()
{
    Declaration::Type VarType;
    llvm::StringRef VarName;
    Expr* Initializer = nullptr;
    std::vector<Expr*> ArrayInitializer;

    if (Tok.is(Token::KW_var)) 
    {
        advance();
        if (expect(Token::ident)) 
            goto _error; // consume 'var'
        VarName = Tok.getText();
        advance(); // consume identifier

        if (expect(Token::KW_int) && expect(Token::KW_float) && expect(Token::KW_bool))
            goto _error;

        if (Tok.is(Token::KW_int)) VarType = Declaration::Type::Int;
        else if (Tok.is(Token::KW_float)) VarType = Declaration::Type::Float;
        else if (Tok.is(Token::KW_bool)) VarType = Declaration::Type::Bool;
        else goto _error;

        advance();

        if (Tok.is(Token::assign)) {
            advance(); // consume '='
            Initializer = parseExpr();
            if (!Initializer) goto _error;
        }

        if (expect(Token::semicolon)) goto _error;
        advance(); // consume ';'

        return new Declaration(VarName, VarType, Initializer);
    }
    else if (Tok.is(Token::KW_array))
    {
        VarType = Declaration::Type::Array;
        advance(); // consume 'array'

        if (expect(Token::ident)) goto _error;
        VarName = Tok.getText();
        advance(); // consume identifier

        if (Tok.is(Token::assign)) {
            advance(); // consume '='
            if (!Tok.is(Token::l_braket)) goto _error; 
            advance(); // consume '['

            do {
                Expr* E = parseExpr();
                if (!E) goto _error;
                ArrayInitializer.push_back(E);

                if (Tok.is(Token::comma)) advance(); // consume ','
                else break;
            } while (!Tok.is(Token::r_braket));

            if (!Tok.is(Token::r_braket)) goto _error;
            advance(); // consume ']'
        }

        if (expect(Token::semicolon)) goto _error;
        advance(); // consume ';'

        return new Declaration(VarName, ArrayInitializer);
    }

    _error:
    while (Tok.getKind() != Token::eoi) 
        advance();
    return nullptr;
}

Assignment *Parser::parseAssign()
{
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
        if (F == nullptr) goto _error;
        F2 = (Final *)(parseFinal());
        if (F2 == nullptr) goto _error;
        F3 = (Final *)(parseFinal());
        if (F3 == nullptr) goto _error;
        return new Assignment(F, F2, F3, Assignment::ADD_Assign);
    }
    else if (Tok.is(Token::KW_SUB))
    {
        advance();
        F = (Final *)(parseFinal());
        if (F == nullptr) goto _error;
        F2 = (Final *)(parseFinal());
        if (F2 == nullptr) goto _error;
        F3 = (Final *)(parseFinal());
        if (F3 == nullptr) goto _error;
        return new Assignment(F, F2, F3, Assignment::SUB_Assign);
    }
    else if (Tok.is(Token::KW_MUL))
    {
        advance();
        F = (Final *)(parseFinal());
        if (F == nullptr) goto _error;
        F2 = (Final *)(parseFinal());
        if (F2 == nullptr) goto _error;
        F3 = (Final *)(parseFinal());
        if (F3 == nullptr) goto _error;
        return new Assignment(F, F2, F3, Assignment::MUL_Assign);
    }
    else if (Tok.is(Token::KW_DIV))
    {
        advance();
        F = (Final *)(parseFinal());
        if (F == nullptr) goto _error;
        F2 = (Final *)(parseFinal());
        if (F2 == nullptr) goto _error;
        F3 = (Final *)(parseFinal());
        if (F3 == nullptr) goto _error;
        return new Assignment(F, F2, F3, Assignment::DIV_Assign);
    }
    else if (Tok.is(Token::KW_MOD))
    {
        advance();
        F = (Final *)(parseFinal());
        if (F == nullptr) goto _error;
        F2 = (Final *)(parseFinal());
        if (F2 == nullptr) goto _error;
        F3 = (Final *)(parseFinal());
        if (F3 == nullptr) goto _error;
        return new Assignment(F, F2, F3, Assignment::MOD_Assign);
    }
    else if (Tok.is(Token::KW_INC))
    {
        advance();
        F = (Final *)(parseFinal());
        if (F == nullptr) goto _error;
        return new Assignment(F, Assignment::INC_Assign);
    }
    else if (Tok.is(Token::KW_DEC))
    {
        advance();
        F = (Final *)(parseFinal());
        if (F == nullptr) goto _error;
        return new Assignment(F, Assignment::DEC_Assign);
    }
    else if (Tok.is(Token::KW_PLE))
    {
        advance();
        F = (Final *)(parseFinal());
        if (F == nullptr) goto _error;
        F2 = (Final *)(parseFinal());
        if (F2 == nullptr) goto _error;
        return new Assignment(F, F2, Assignment::PLE_Assign);
    }
    else if (Tok.is(Token::KW_MIE))
    {
        advance();
        F = (Final *)(parseFinal());
        if (F == nullptr) goto _error;
        F2 = (Final *)(parseFinal());
        if (F2 == nullptr) goto _error;
        return new Assignment(F, F2, Assignment::MIE_Assign);
    }
    else if (Tok.is(Token::KW_AND))
    {
        advance();
        F = (Final *)(parseFinal());
        if (F == nullptr) goto _error;
        F2 = (Final *)(parseFinal());
        if (F2 == nullptr) goto _error;
        F3 = (Final *)(parseFinal());
        if (F3 == nullptr) goto _error;
        return new Assignment(F, F2, F3, Assignment::AND_Assign);
    }
    else if (Tok.is(Token::KW_OR))
    {
        advance();
        F = (Final *)(parseFinal());
        if (F == nullptr) goto _error;
        F2 = (Final *)(parseFinal());
        if (F2 == nullptr) goto _error;
        F3 = (Final *)(parseFinal());
        if (F3 == nullptr) goto _error;
        return new Assignment(F, F2, F3, Assignment::OR_Assign);
    }
    //reza

    F = (Final *)(parseFinal());
    if (F == nullptr)
    {
        goto _error;
    }

    if (Tok.is(Token::assign))
    {
        AK = Assignment::Assign;
    }
    else
    {
        error();
        goto _error;
    }
    advance();
    E = parseExpr();
    if(E){
        return new Assignment(F, E, AK);
    }
    else{
        goto _error;
    }

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Expr *Parser::parseExpr()
{
    Expr *Left = parseTerm();
    if (Left == nullptr)
    {
        goto _error;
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
            goto _error;
        }
        advance();
        Expr *Right = parseTerm();
        if (Right == nullptr)
        {
            goto _error;
        }
        Left = new BinaryOp(Op, Left, Right);
    }
    return Left;

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Expr *Parser::parseTerm()
{
    Expr *Left = parseFactor();
    if (Left == nullptr)
    {
        goto _error;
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
            goto _error;
        }
        advance();
        Expr *Right = parseFactor();
        if (Right == nullptr)
        {
            goto _error;
        }
        Left = new BinaryOp(Op, Left, Right);
    }
    return Left;

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Expr *Parser::parseFactor()
{
    Expr *Left = parseUnaryOp();
    if (Left == nullptr)
    {
        goto _error;
    }
    while (Tok.is(Token::exp)) { // '^'
        advance();
        Expr* Right = parseFactor();
        if (!Right) goto _error;

        Left = new BinaryOp(BinaryOp::Exp, Left, Right);
    }

    return Left;

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Expr* Parser::parseUnaryOp()
{
    if (Tok.is(Token::plus_plus) || Tok.is(Token::minus_minus))
    {
        Token::TokenKind opTok = Tok.getKind();
        advance(); // consume ++ or --

        // expect an identifier (or array iteration) after prefix operator
        if (!Tok.is(Token::ident))
            goto _error;

        // parseIdentifierC will return Final(Ident) or ArrayIteration
        Expr* id = parseIdentifierC();
        if (!id) goto _error;

        if (opTok == Token::plus_plus)
            return new UnaryOp(UnaryOp::PreIncrement, id);
        else
            return new UnaryOp(UnaryOp::PreDecrement, id);
    }

    if (Tok.is(Token::ident)) {
        Expr* id = parseIdentifierC();
        if (!id) goto _error;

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

    _error:
        while (!Tok.is(Token::eoi))
            advance();
        return nullptr;
}

Expr* Parser::parseFinal()
{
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
        if (!consume(Token::r_paren)) goto _error;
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
    }

    // otherwise → error
    _error:
        while (!Tok.is(Token::eoi))
            advance();
        return nullptr;
}

Expr* Parser::parseIdentifierC()
{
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
}

Logic* Parser::parseComparison()
{
    Logic *Res = nullptr;
    if (Tok.is(Token::l_paren)) {
        advance();
        Res = parseLogic();
        if (Res == nullptr)
        {
            goto _error;
        }
        if (!consume(Token::r_paren))
            goto _error;
    }
    else {
        Expr *Left = parseExpr();
        if(Left == nullptr){
            goto _error;
        }
        Comparison::Operator Op;
            if (Tok.is(Token::eq))
                Op = Comparison::Equal;
            else if (Tok.is(Token::neq))
                Op = Comparison::Not_equal;
            else if (Tok.is(Token::gt))
                Op = Comparison::Greater;
            else if (Tok.is(Token::lt))
                Op = Comparison::Less;
            else if (Tok.is(Token::gte))
                Op = Comparison::Greater_equal;
            else if (Tok.is(Token::lte))
                Op = Comparison::Less_equal;    
            else
            {
                return new Comparison(Left); 
            }
            advance();
            Expr *Right = parseExpr();
            if (!Right)
            {
                goto _error;
            }
            
            Res = new Comparison(Left, Right, Op);
    }
    
    return Res;

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Logic *Parser::parseLogic()
{
    Logic *Left = parseComparison();
    if (Left == nullptr)
    {
        goto _error;
    }
    while (Tok.isOneOf(Token::KW_and, Token::KW_or))
    {
        LogicalExpr::Operator Op;
        if (Tok.is(Token::KW_and))
            Op = LogicalExpr::And;
        else if (Tok.is(Token::KW_or))
            Op = LogicalExpr::Or;
        else {
            error();
            goto _error;
        }
        advance();
        Logic *Right = parseComparison();
        if (Right == nullptr)
        {
            goto _error;
        }
        Left = new LogicalExpr(Left, Right, Op);
    }
    return Left;

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

//Hanie
Program* Parser::parseStatement()
{
    if (Tok.is(Token::KW_if))       return parseIf();
    if (Tok.is(Token::KW_for))      return parseFor();
    if (Tok.is(Token::KW_foreach))  return parseForeach();
    if (Tok.is(Token::KW_match))  return parseMatch();
    if (Tok.is(Token::KW_print))  return parsePrint();
    // Otherwise → must be assignment
    return parseAssign();
}

STMs* Parser::parseBlock()
{
    if (!consume(Token::l_brace)) return nullptr;
    advance();

    STMs* block = new STMs();

    while (!Tok.is(Token::r_brace))
    {
        Program* stmt = parseStatement();
        if (!stmt) goto _error;
        block->add(stmt);

        if (!consume(Token::semicolon)) goto _error;
        advance();
    }

    advance();
    return block;

    _error:
        while (!Tok.is(Token::eoi))
            advance();
        return nullptr;
}

IfStmt* Parser::parseIf()
{
    if (!consume(Token::KW_if)) goto _error;
    advance();

    if (!consume(Token::l_paren)) goto _error;
    advance();

    Logic* cond = parseLogic();
    if (!cond) goto _error;

    if (!consume(Token::r_paren)) goto _error;
    advance();

    STMs* ifBody = parseBlock();
    if (!ifBody) goto _error;

    IfStmt* ifstmt = new IfStmt(cond, ifBody);

    while (Tok.is(Token::KW_else_if))
    {
        advance();

        if (!consume(Token::l_paren)) goto _error;
        advance();

        Logic* elifCond = parseLogic();
        if (!elifCond) goto _error;

        if (!consume(Token::r_paren)) goto _error;
        advance();

        STMs* elifBody = parseBlock();
        if (!elifBody) goto _error;

        ifstmt->addElseIf(new ElseIfStmt(elifCond, elifBody));
    }

    if (Tok.is(Token::KW_else))
    {
        advance();
        STMs* elseBody = parseBlock();
        if (!elseBody) goto _error;

        ifstmt->setElse(elseBody);
    }

    return ifstmt;

    _error:
        while (!Tok.is(Token::eoi))
            advance();
        return nullptr;
}

ForStmt* Parser::parseFor()
{
    if (!Tok.is(Token::KW_for))
        return nullptr;
    advance(); // consume 'for'

    if (!consume(Token::l_paren))
        return nullptr;
    advance(); // consume '('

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
                goto _error;
            name = Tok.getText();
            advance();

            Expr* initExpr = nullptr;
            if (Tok.is(Token::assign)) {
                advance(); // consume '='
                initExpr = parseExpr();
                if (!initExpr) goto _error;
            }

            if (!consume(Token::semicolon)) goto _error;
            advance();

            init = new Declaration(name, type, initExpr);
        }
        // array declaration
        else if (Tok.is(Token::KW_array)) {
            advance(); // consume 'array'
            if (!Tok.is(Token::ident)) goto _error;
            llvm::StringRef name = Tok.getText();
            advance();

            std::vector<Expr*> arrayElems;

            if (Tok.is(Token::assign)) {
                advance(); // consume '='
                if (!consume(Token::l_braket)) goto _error;
                advance();

                while (!Tok.is(Token::r_braket)) {
                    Expr* e = parseExpr();
                    if (!e) goto _error;
                    arrayElems.push_back(e);

                    if (Tok.is(Token::comma)) advance();
                    else break;
                }

                if (!consume(Token::r_braket)) goto _error;
                advance();
            }

            if (!consume(Token::semicolon)) goto _error;
            advance();

            init = new Declaration(name, arrayElems);
        }
        // assignment (identifier = expr)
        else if (Tok.is(Token::ident)) {
            Final* left = new Final(Final::Ident, Tok.getText());
            advance();

            if (!Tok.is(Token::assign)) goto _error;
            advance(); // consume '='

            Expr* right = parseExpr();
            if (!right) goto _error;

            if (!consume(Token::semicolon)) goto _error;
            advance();

            init = new Assignment(left, right, Assignment::Assign);
        }
    }

    Logic* cond = nullptr;
    if (!Tok.is(Token::semicolon)) {
        cond = parseLogic();
        if (!cond) goto _error;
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
                if (!right) goto _error;
                update = new Assignment(left, right, Assignment::Assign);
            } else goto _error;
        } else goto _error;
    }

    if (!consume(Token::r_paren)) goto _error;
    advance(); // consume ')'

    STMs* body = parseBlock();
    if (!body) goto _error;

    return new ForStmt(init, cond, update, body);

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

ForeachStmt* Parser::parseForeach()
{
    if (!Tok.is(Token::KW_foreach))
        goto _error;
    advance(); // consume 'foreach'

    // (
    if (!Tok.is(Token::l_paren))
        goto _error;
    advance();

    // ident
    if (!Tok.is(Token::ident))
        goto _error;

    std::string iter = Tok.getText().str();
    advance();

    // in
    if (!Tok.is(Token::KW_in))
        goto _error;
    advance();

    // ident
    if (!Tok.is(Token::ident))
        goto _error;

    std::string arrayName = Tok.getText().str();
    advance();

    // )
    if (!Tok.is(Token::r_paren))
        goto _error;
    advance();

    // block 
    STMs* body = parseBlock();
    if (!body)
        goto _error;

    return new ForeachStmt(iter, arrayName, body);

    _error:
        while (!Tok.is(Token::eoi))
            advance();
        return nullptr;
}
//Hanie

//Hana

MathFunc *Parser::parseMathFunc()
{
    Expr *Arg = nullptr;

    if (Tok.is(Token::KW_to_int))
    {
        advance();
        if (!consume(Token::l_paren)) 
            goto _error;
        Arg = parseExpr();
        if (!Arg) 
            goto _error;
        if (!consume(Token::r_paren)) 
            goto _error;
        return new ToInt(Arg);
    }
    else if (Tok.is(Token::KW_to_float))
    {
        advance();
        if (!consume(Token::l_paren)) 
            goto _error;
        Arg = parseExpr();
        if (!Arg) 
            goto _error;
        if (!consume(Token::r_paren)) 
            goto _error;
        return new ToFloat(Arg);
    }
    else if (Tok.is(Token::KW_to_bool))
    {
        advance();
        if (!consume(Token::l_paren)) 
            goto _error;
        Arg = parseExpr();
        if (!Arg) 
            goto _error;
        if (!consume(Token::r_paren)) 
            goto _error;
        return new ToBool(Arg);
    }
    else if (Tok.is(Token::KW_abs))
    {
        advance();
        if (!consume(Token::l_paren)) 
            goto _error;
        Arg = parseExpr();
        if (!Arg) 
            goto _error;
        if (!consume(Token::r_paren)) 
            goto _error;
        return new Abs(Arg);
    }else return nullptr;

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

ArrayFunc *Parser::parseArrayFunc()
{
    Expr *Arr = nullptr;
    Expr *Pos = nullptr;
    Logic *Cond = nullptr;
    Final *LoopVar = nullptr;
    Expr *GenExpr = nullptr;

    if (Tok.is(Token::KW_length))
    {
        advance();
        if (!consume(Token::l_paren)) 
            goto _error;
        Arr = parseExpr();
        if (!Arr) 
            goto _error;
        if (!consume(Token::r_paren)) 
            goto _error;
        return new Length(Arr);
    }
    else if (Tok.is(Token::KW_max))
    {
        advance();
        if (!consume(Token::l_paren)) 
            goto _error;
        Arr = parseExpr();
        if (!Arr) 
            goto _error;
        if (!consume(Token::r_paren)) 
            goto _error;
        return new Max(Arr);
    }
    else if (Tok.is(Token::KW_index))
    {
        advance();
        if (!consume(Token::l_paren)) 
            goto _error;
        Arr = parseExpr();
        if (!Arr) 
            goto _error;
        if (!consume(Token::comma)) 
            goto _error;
        Pos = parseExpr();
        if (!Pos) 
            goto _error;
        if (!consume(Token::r_paren)) 
            goto _error;
        return new Index(Arr, Pos);
    }
    else if (Tok.is(Token::KW_find))
    {
        advance();
        if (!consume(Token::l_paren)) 
            goto _error;
        Arr = parseExpr();
        if (!Arr) 
            goto _error;
        if (!consume(Token::comma)) 
            goto _error;
        Cond = parseLogic();
        if (!Cond) 
            goto _error;
        if (!consume(Token::r_paren)) 
            goto _error;
        return new Find(Arr, Cond);
    }
    else if (Tok.is(Token::l_braket)) // RangeComprehension
    {
        advance();
        GenExpr = parseExpr();
        if (!GenExpr) 
            goto _error;
        if (!consume(Token::KW_for)) 
            goto _error;
        if (!Tok.is(Token::ident)) goto _error;
        llvm::StringRef Name = Tok.getText();
        advance();
        LoopVar = new Final(Final::Ident, Name);
        if (!LoopVar) 
            goto _error;
        if (!consume(Token::KW_in)) 
            goto _error;
        Arr = parseExpr();
        if (!Arr) 
            goto _error;

        if (Tok.is(Token::KW_if))
        {
            advance();
            Cond = parseLogic();
            if (!Cond) 
                goto _error;
        }

        if (!consume(Token::r_braket)) 
            goto _error;
        return new RangeComprehension(GenExpr, LoopVar, Arr, Cond);
    }

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

//Hana

//reza
PrintStmt *Parser::parsePrint()
{
    if (!expect(Token::KW_print))
        goto _error;
    advance();

    if (!expect(Token::l_paren))
        goto _error;
    advance();

    Logic* E = parseLogic()
    if (!E)
        goto _error;

    if (!expect(Token::r_paren))
        goto _error;
    advance();

    if (!expect(Token::semicolon))
        goto _error;

    return new PrintStmt(E);

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

MatchStmt* Parser::parseMatch()
{
    if (!expect(Token::KW_match)) goto _error;
    advance(); // consume 'match'

    Expr* MatchExpr = parseExpr(); 
    if (!MatchExpr) goto _error;

    if (!consume(Token::l_brace)) goto _error;
    advance(); // consume '{'

    llvm::SmallVector<CaseStmt*, 8> Cases;
    Program* DefaultStmt = nullptr;
    bool HasDefault = false;

    while (Tok.is(Token::KW_case)) {
        advance(); // consume 'case'

        Expr* CaseValue = parseExpr(); // expr
        if (!CaseValue) goto _error;

        if (!consume(Token::colon)) goto _error;
        advance(); // consume ':'

        Program* Body = parseCaseBody();
        if (!Body) goto _error;

        Cases.push_back(new CaseStmt(CaseValue, Body));

        if (!consume(Token::semicolon)) goto _error;
        advance();
    }

    if (!consume(Token::r_brace)) goto _error;
    advance(); // consume '}'

    return new MatchStmt(MatchExpr, Cases, DefaultStmt, HasDefault);

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}
//reza