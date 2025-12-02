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
        case Token::KW_int:
            Declaration *d;
            d = parseDec();
            if (d)
                data.push_back(d);
            else {
                goto _error;
            }
            break;
        case Token::ident:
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
            break;
        case Token::KW_if:
            IfStmt *i;
            i = parseIf();
            if (i)
                data.push_back(i);
            else {
                goto _error;
            }
            break;
        case Token::KW_loopc:
            IterStmt *l;
            l = parseIter();
            if (l)
                data.push_back(l);
            else {
                goto _error;
            }
            break;
        //Hanie
        case Token::KW_for:
         {
            ForStmt *F = parseFor();
            if (F) data.push_back(F);
           else goto _error;
           break;
        }
        case Token::KW_foreach:
        {
            ForeachStmt *fe = parseForeach();
            if (fe) data.push_back(fe);
            else goto _error;
            break;
        }
        case Token::KW_iter:
        {
           IterStmt *iter = parseIter();
           if (iter) data.push_back(iter);
           else goto _error;
           break;
        }
        //Hanie
        //reza
        case Token::KW_print:
        {
            PrintStmt *p = parsePrint();
            if (p) data.push_back(p);
            else goto _error;
            break;
        }
        case Token::KW_match:
        {
            MatchStmt *m = parseMatch();
            if (m) data.push_back(m);
            else goto _error;
            break;
        }
        //reza
        default:
            error();
            goto _error;
            break;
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

Declaration *Parser::parseDec()
{
    Expr *E;
    llvm::SmallVector<llvm::StringRef, 8> Vars;
    llvm::SmallVector<Expr *, 8> Values;
    int count = 1;
    
    if (expect(Token::KW_int)){
        goto _error;
    }

    advance();
    
    if (expect(Token::ident)){
        goto _error;
    }

    Vars.push_back(Tok.getText());
    advance();

    
    while (Tok.is(Token::comma))
    {
        advance();
        if (expect(Token::ident)){
            goto _error;
        }
            
        Vars.push_back(Tok.getText());
        count++;
        advance();
    }

    if (Tok.is(Token::assign))
    {
        advance();
        E = parseExpr();
        if(E){
            Values.push_back(E);
            count--; 
        }
        else{
            goto _error;
        }
        
        while (Tok.is(Token::comma))
        {   
            if (count == 0){
                error();
                goto _error;
            }

            advance();
            E = parseExpr();
            if(E){
                Values.push_back(E);
                count--; 
            }
            else{
                goto _error;
            }
        }
    }

    if (expect(Token::semicolon)){
        goto _error;
    }


    return new Declaration(Vars, Values);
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
    else if (Tok.is(Token::plus_assign))
    {
        AK = Assignment::Plus_assign;
    }
    else if (Tok.is(Token::minus_assign))
    {
        AK = Assignment::Minus_assign;
    }
    else if (Tok.is(Token::star_assign))
    {
        AK = Assignment::Star_assign;
    }
    else if (Tok.is(Token::slash_assign))
    {
        AK = Assignment::Slash_assign;
    }
    else if (Tok.is(Token::mod_assign))
    {
        AK = Assignment::Mod_assign;
    }
    else if (Tok.is(Token::exp_assign))
    {
        AK = Assignment::Exp_assign;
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
    
    while (Tok.isOneOf(Token::plus, Token::minus , Token::plus_plus))
    {
        BinaryOp::Operator Op;
        if (Tok.is(Token::plus))
            Op = BinaryOp::Plus;
        else if (Tok.is(Token::minus))
            Op = BinaryOp::Minus;
        else if (Tok.is(Token::plus_plus))
            Op = BinaryOp::Plus_Plus;  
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
    Expr *Left = parseFinal();
    if (Left == nullptr)
    {
        goto _error;
    }
    while (Tok.is(Token::exp))
    {
        BinaryOp::Operator Op;
        if (Tok.is(Token::exp))
            Op = BinaryOp::Exp;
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

Expr *Parser::parseFinal()
{
    Expr *Res = nullptr;
    switch (Tok.getKind())
    {
    case Token::number:
        Res = new Final(Final::Number, Tok.getText());
        advance();
        break;
    case Token::ident:
        Res = new Final(Final::Ident, Tok.getText());
        advance();
        break;
    case Token::l_paren:
        advance();
        Res = parseExpr();
        if(Res == nullptr){
            goto _error;
        }
        if (!consume(Token::r_paren))
            break;
        break;
    //Hana: handle math and array functions
    case Token::KW_to_int:
    case Token::KW_to_float:
    case Token::KW_to_bool:
    case Token::KW_abs:
        Res = parseMathFunc();
        if (!Res)
            goto _error;
        break;
    case Token::KW_length:
    case Token::KW_max:
    case Token::KW_index:
    case Token::KW_find:
    case Token::l_braket:  // RangeComprehension
        Res = parseArrayFunc();
        if (!Res)
            goto _error;
        break;
    //Hana
    default:
        error();
        goto _error;
    }
    return Res;

_error:
    while (Tok.getKind() != Token::eoi)
        advance();
    return nullptr;
}

Logic *Parser::parseComparison()
{
    Logic *Res = nullptr;
    if (Tok.is(Token::l_paren)) {
        advance();
        Res = parseLogic();
        if (Res == nullptr)
        {
            goto _error;
        }
        if (consume(Token::r_paren))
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
            else {
                    error();
                    goto _error;
                }
            advance();
            Expr *Right = parseExpr();
            if (Right == nullptr)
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

IfStmt *Parser::parseIf()
{
    llvm::SmallVector<Assignment *, 8> ifAssignments;
    llvm::SmallVector<Assignment *, 8> elseAssignments;
    llvm::SmallVector<elifStmt *, 8> elifStmts;
    Logic *Cond;
    Assignment *ifAsgnmnt;
    Assignment *elseAssignment;

    haveElse = false;

    if (expect(Token::KW_if)){
        goto _error;
    }

    advance();

    Cond = parseLogic();
    if (Cond == nullptr)
    {
        goto _error;
    }

    if (expect(Token::colon)){
        goto _error;
    }
        
    advance();

    if (expect(Token::KW_begin)){
        goto _error;
    }

    advance();
    
    while (!Tok.is(Token::KW_end))
    {
        ifAsgnmnt = parseAssign();
        if(ifAsgnmnt)
           ifAssignments.push_back(ifAsgnmnt);
        else
            goto _error;
        
        if (expect(Token::semicolon))
        {
            goto _error;
        }

        advance();
    }

    advance();

    while (Tok.is(Token::KW_elif)) {

        advance();
        
        elifStmt *elif;
        llvm::SmallVector<Assignment *, 8> elifAssignments;
        Logic *Cond;
        Assignment *elifAssignment;

        Cond = parseLogic();
        if (Cond == nullptr)
        {
            goto _error;
        }

        if (expect(Token::colon)){
            goto _error;
        }

        advance();

        if (expect(Token::KW_begin)){
            goto _error;
        }

        advance();

        while (!Tok.is(Token::KW_end))
        {
            elifAssignment = parseAssign();

            if (elifAssignment)
            {
                elifAssignments.push_back(elifAssignment);                
            }
            else
                goto _error;
            
            if (expect(Token::semicolon))
            {
                goto _error;
            }

            advance();
        }

        elif = new elifStmt(Cond, elifAssignments);
        elifStmts.push_back(elif);
        advance();
    }

    if (Tok.is(Token::KW_else))
    {
        haveElse = true;

        advance();

        if (expect(Token::colon)){
            goto _error;
        }

        advance();

        if (expect(Token::KW_begin)){
            goto _error;
        }
        
        advance();

        while (!Tok.is(Token::KW_end))
        {
            elseAssignment = parseAssign();
            if(elseAssignment)
                elseAssignments.push_back(elseAssignment);
            else
                goto _error;

            if (expect(Token::semicolon))
            {
                goto _error;
            }

            advance();
        }

    }


    return new IfStmt(Cond, ifAssignments, elseAssignments, elifStmts);

_error:
    while (Tok.getKind() != Token::eoi)
        advance();
    return nullptr;
}
//Hanie

ForStmt *Parser::parseFor()
{
    Assignment *Init = nullptr;
    Logic *Cond = nullptr;
    Assignment *Inc = nullptr;
    llvm::SmallVector<Assignment*, 8> body;

    if (expect(Token::KW_for))
        goto _error;

    advance();   
    
    if (!consume(Token::l_paren)) 
            goto _error;
    advance();

    Init = parseAssign();
    if (!Init) goto _error;

    if (expect(Token::semicolon)) goto _error;
    advance();

    Cond = parseLogic();
    if (!Cond) goto _error;

    if (expect(Token::semicolon)) goto _error;
    advance();

   
    Inc = parseAssign();
    if (!Inc) goto _error;

    if (!consume(Token::r_paren)) 
            goto _error;
    advance();

    if (expect(Token::l_brace)) goto _error;
    advance(); 

   
    while (!Tok.is(Token::r_brace))
    {
        Assignment *A = parseAssign();
        if (!A) goto _error;

        if (expect(Token::semicolon)) goto _error;
        advance();

        body.push_back(A);
    }
    advance();
    return new ForStmt(Init, Cond, Inc, body);

_error:
    while (Tok.getKind() != Token::eoi)
        advance();
    return nullptr;
}

ForeachStmt* Parser::parseForeach()
{
    Final *Var = nullptr;
    Expr *Array = nullptr;
    llvm::SmallVector<Assignment*, 8> Body;

   
    if (expect(Token::KW_foreach)) goto _error;
    advance(); 
    
    if (!consume(Token::l_paren)) 
            goto _error;
    advance();
 
    Var = (Final *)parseFinal();
    if (!Var) 
        goto _error;
    advance();

  
    if (expect(Token::KW_in)) goto _error;
    advance();
    
   
    Array = parseExpr();
    if (!Array) goto _error;
    
    if (!consume(Token::r_paren))  goto _error;
    advance();
    
    if (expect(Token::l_brace)) goto _error;
    advance();

   
    while (!Tok.is(Token::r_brace))
    {
        Assignment *A = parseAssign();
        if (!A) goto _error;

        if (expect(Token::semicolon)) goto _error;
        advance();

        Body.push_back(A);
    }


    advance();

    return new ForeachStmt(Var, Array, Body);

_error:
    while (Tok.getKind() != Token::eoi)
        advance();
    return nullptr;
}

IterStmt *Parser::parseIter()
{
    Assignment *Init = nullptr;
    Logic *Cond = nullptr;
    Assignment *Inc = nullptr;
    llvm::SmallVector<Assignment*, 8> body;

    if (expect(Token::KW_iter))
        goto _error;

    advance();   
    
    if (!consume(Token::l_paren)) 
            goto _error;
    advance();

    Init = parseAssign();
    if (!Init) goto _error;

    if (expect(Token::semicolon)) goto _error;
    advance();

    Cond = parseLogic();
    if (!Cond) goto _error;

    if (expect(Token::semicolon)) goto _error;
    advance();

   
    Inc = parseAssign();
    if (!Inc) goto _error;

    if (!consume(Token::r_paren)) 
            goto _error;
    advance();

    if (expect(Token::l_brace)) goto _error;
    advance(); 

   
    while (!Tok.is(Token::r_brace))
    {
        Assignment *A = parseAssign();
        if (!A) goto _error;

        if (expect(Token::semicolon)) goto _error;
        advance();

        body.push_back(A);
    }
    advance();
    return new IterStmt(Init, Cond, Inc, body);

_error:
    while (Tok.getKind() != Token::eoi)
        advance();
    return nullptr;
}
//Hanie


//Hana

Expr *Parser::parseMathFunc()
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
    }

    _error:
        while (Tok.getKind() != Token::eoi)
            advance();
        return nullptr;
}

Expr *Parser::parseArrayFunc()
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
    else if (Tok.is(Token::l_bracket)) // RangeComprehension
    {
        advance();
        GenExpr = parseExpr();
        if (!GenExpr) 
            goto _error;
        if (!consume(Token::KW_for)) 
            goto _error;
        if (!Tok.is(Token::ident)) 
            goto _error;
        LoopVar = (Final *)parseFinal();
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

        if (!consume(Token::r_bracket)) 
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
    Expr *E = nullptr;

    if (expect(Token::KW_print))
        goto _error;
    
    advance();

    if (expect(Token::l_paren))
        goto _error;
    
    advance();

    E = parseExpr();
    if (!E)
        goto _error;

    if (expect(Token::r_paren))
        goto _error;
    
    advance();

    if (expect(Token::semicolon))
        goto _error;

    return new PrintStmt(E);

_error:
    while (Tok.getKind() != Token::eoi)
        advance();
    return nullptr;
}

MatchStmt *Parser::parseMatch()
{
    Expr *MatchExpr = nullptr;
    llvm::SmallVector<CaseStmt *, 8> Cases;
    llvm::SmallVector<Assignment *, 8> DefaultAssignments;
    bool HasDefault = false;
    bool DefaultHasBreak = false;

    if (expect(Token::KW_match))
        goto _error;
    
    advance();

    if (expect(Token::l_paren))
        goto _error;
    
    advance();

    MatchExpr = parseExpr();
    if (!MatchExpr)
        goto _error;

    if (expect(Token::r_paren))
        goto _error;
    
    advance();

    if (expect(Token::l_brace))
        goto _error;
    
    advance();

    // Parse cases
    while (Tok.is(Token::KW_case))
    {
        advance(); // consume 'case'

        Expr *CaseValue = parseExpr();
        if (!CaseValue)
            goto _error;

        if (expect(Token::colon))
            goto _error;
        
        advance();

        if (expect(Token::l_brace))
            goto _error;
        
        advance();

        llvm::SmallVector<Assignment *, 8> CaseAssignments;
        bool HasBreak = false;

        while (!Tok.is(Token::r_brace))
        {
            Assignment *A = parseAssign();
            if (!A)
                goto _error;

            if (expect(Token::semicolon))
                goto _error;
            
            advance();

            CaseAssignments.push_back(A);
        }

        advance(); // consume '}'

        // Check for break
        if (Tok.is(Token::KW_break))
        {
            HasBreak = true;
            advance();
            if (expect(Token::semicolon))
                goto _error;
            advance();
        }

        CaseStmt *Case = new CaseStmt(CaseValue, CaseAssignments, HasBreak);
        Cases.push_back(Case);
    }

    // Parse default case if exists
    if (Tok.is(Token::KW_default))
    {
        HasDefault = true;
        advance();

        if (expect(Token::colon))
            goto _error;
        
        advance();

        if (expect(Token::l_brace))
            goto _error;
        
        advance();

        while (!Tok.is(Token::r_brace))
        {
            Assignment *A = parseAssign();
            if (!A)
                goto _error;

            if (expect(Token::semicolon))
                goto _error;
            
            advance();

            DefaultAssignments.push_back(A);
        }

        advance(); // consume '}'

        // Check for break
        if (Tok.is(Token::KW_break))
        {
            DefaultHasBreak = true;
            advance();
            if (expect(Token::semicolon))
                goto _error;
            advance();
        }
    }

    if (expect(Token::r_brace))
        goto _error;
    
    advance();

    return new MatchStmt(MatchExpr, Cases, DefaultAssignments, HasDefault, DefaultHasBreak);

_error:
    while (Tok.getKind() != Token::eoi)
        advance();
    return nullptr;
}
//reza

//reza
PrintStmt *Parser::parsePrint()
{
    Expr *E = nullptr;

    if (expect(Token::KW_print))
        goto _error;
    
    advance();

    if (expect(Token::l_paren))
        goto _error;
    
    advance();

    E = parseExpr();
    if (!E)
        goto _error;

    if (expect(Token::r_paren))
        goto _error;
    
    advance();

    if (expect(Token::semicolon))
        goto _error;

    return new PrintStmt(E);

_error:
    while (Tok.getKind() != Token::eoi)
        advance();
    return nullptr;
}

MatchStmt *Parser::parseMatch()
{
    Expr *MatchExpr = nullptr;
    llvm::SmallVector<CaseStmt *, 8> Cases;
    llvm::SmallVector<Assignment *, 8> DefaultAssignments;
    bool HasDefault = false;
    bool DefaultHasBreak = false;

    if (expect(Token::KW_match))
        goto _error;
    
    advance();

    if (expect(Token::l_paren))
        goto _error;
    
    advance();

    MatchExpr = parseExpr();
    if (!MatchExpr)
        goto _error;

    if (expect(Token::r_paren))
        goto _error;
    
    advance();

    if (expect(Token::l_brace))
        goto _error;
    
    advance();

    // Parse cases
    while (Tok.is(Token::KW_case))
    {
        advance(); // consume 'case'

        Expr *CaseValue = parseExpr();
        if (!CaseValue)
            goto _error;

        if (expect(Token::colon))
            goto _error;
        
        advance();

        if (expect(Token::l_brace))
            goto _error;
        
        advance();

        llvm::SmallVector<Assignment *, 8> CaseAssignments;
        bool HasBreak = false;

        while (!Tok.is(Token::r_brace))
        {
            Assignment *A = parseAssign();
            if (!A)
                goto _error;

            if (expect(Token::semicolon))
                goto _error;
            
            advance();

            CaseAssignments.push_back(A);
        }

        advance(); // consume '}'

        // Check for break
        if (Tok.is(Token::KW_break))
        {
            HasBreak = true;
            advance();
            if (expect(Token::semicolon))
                goto _error;
            advance();
        }

        CaseStmt *Case = new CaseStmt(CaseValue, CaseAssignments, HasBreak);
        Cases.push_back(Case);
    }

    // Parse default case if exists
    if (Tok.is(Token::KW_default))
    {
        HasDefault = true;
        advance();

        if (expect(Token::colon))
            goto _error;
        
        advance();

        if (expect(Token::l_brace))
            goto _error;
        
        advance();

        while (!Tok.is(Token::r_brace))
        {
            Assignment *A = parseAssign();
            if (!A)
                goto _error;

            if (expect(Token::semicolon))
                goto _error;
            
            advance();

            DefaultAssignments.push_back(A);
        }

        advance(); // consume '}'

        // Check for break
        if (Tok.is(Token::KW_break))
        {
            DefaultHasBreak = true;
            advance();
            if (expect(Token::semicolon))
                goto _error;
            advance();
        }
    }

    if (expect(Token::r_brace))
        goto _error;
    
    advance();

    return new MatchStmt(MatchExpr, Cases, DefaultAssignments, HasDefault, DefaultHasBreak);

_error:
    while (Tok.getKind() != Token::eoi)
        advance();
    return nullptr;
}
//reza