#ifndef AST_H
#define AST_H

#include "llvm/ADT/SmallVector.h"
#include "llvm/ADT/StringRef.h"

// Forward declarations of classes used in the AST
class AST;
class Expr;
class Program;
class Declaration;
class Final;
class BinaryOp;
class Assignment;
class Logic;
class Comparison;
class LogicalExpr;
class IfStmt;
class elifStmt;
class PrintStmt;        //reza
class MatchStmt;        //reza
class CaseStmt;         //reza
//Hana
class MathFunc;
class ToInt;
class ToFloat;
class ToBool;
class Abs;
class Length;
class Max;
class Index;
class Find;
class RangeComprehension;
//Hana

//Hanie
class IfStmt;
class ElseifStmt;
class ElseStmt;
class ForStmt;
class ForeachStmt;
class IterStmt;
//Hanie

// ASTVisitor class defines a visitor pattern to traverse the AST
class ASTVisitor
{
public:
  // Virtual visit functions for each AST node type
  virtual void visit(AST &) {}                         // Visit the base AST node
  virtual void visit(Expr &) {}                        // Visit the expression node
  virtual void visit(Program &) {}                     // Visit the group of expressions node
  virtual void visit(Final &) = 0;                     // Visit the Final node
  virtual void visit(BinaryOp &) = 0;                  // Visit the binary operation node
  virtual void visit(Assignment &) = 0;                // Visit the assignment expression node
  virtual void visit(Declaration &) = 0;               // Visit the variable declaration node
  virtual void visit(Logic &) {}                       // Visit the Logic node
  virtual void visit(Comparison &) = 0;                // Visit the Comparison node
  virtual void visit(LogicalExpr &) = 0;               // Visit the LogicalExpr node
  virtual void visit(IfStmt &) = 0;                    // Visit the IfStmt node
  virtual void visit(IterStmt &) = 0;                  // Visit the IterStmt node               //Hanie
  virtual void visit(elifStmt &) = 0;                  // Visit the elifStmt node
  virtual void visit(ToInt &) = 0;                     // Visit the ToInt node                   //Hana   
  virtual void visit(ToFloat &) = 0;                   // Visit the ToFloat node                 //Hana   
  virtual void visit(ToBool &) = 0;                    // Visit the ToBool node                  //Hana   
  virtual void visit(Abs &) = 0;                       // Visit the Abs node                     //Hana   
  virtual void visit(Length &) = 0;                    // Visit the Length node                  //Hana   
  virtual void visit(Max &) = 0;                       // Visit the Max node                     //Hana   
  virtual void visit(Index &) = 0;                     // Visit the Index node                   //Hana   
  virtual void visit(Find &) = 0;                      // Visit the Find node                    //Hana   
  virtual void visit(RangeComprehension &) = 0;        // Visit the RangeComprehension node      //Hana   
  virtual void visit(ForStmt &) = 0;                   //visit the ForStmt node                  //Hanie
  virtual void visit(ForeachStmt &) = 0;               // visit the ForeachStmt node             //Hanie
  virtual void visit(IfStmt &) = 0;                    // Visit the IfStmt node                  //Hanie
  virtual void visit(IterStmt &) = 0;                  // Visit the IterStmt node               //Hanie
  virtual void visit(ElseifStmt &) = 0;                // Visit the elifStmt node             //Hanie
  virtual void visit(ElseStmt &) = 0;                  // Visit the elifStmt node             //Hanie
  virtual void visit(PrintStmt &) = 0;                 // visit the PrintStmt node               //reza
  virtual void visit(MatchStmt &) = 0;                 // visit the MatchStmt node               //reza
  virtual void visit(CaseStmt &) = 0;                  // visit the CaseStmt node                //reza

};

// AST class serves as the base class for all AST nodes
class AST
{
public:
  virtual ~AST() {}
  virtual void accept(ASTVisitor &V) = 0;    // Accept a visitor for traversal
};

// Expr class represents an expression in the AST
class Expr : public AST
{
public:
  Expr() {}
};

class Logic : public AST
{
public:
  Logic() {}
};

// Program class represents a group of expressions in the AST
class Program : public AST
{
  using dataVector = llvm::SmallVector<AST *>;

private:
  dataVector data;                          // Stores the list of expressions

public:
  Program(llvm::SmallVector<AST *> data) : data(data) {}
  Program() = default;

  llvm::SmallVector<AST *> getdata() { return data; }

  dataVector::const_iterator begin() { return data.begin(); }

  dataVector::const_iterator end() { return data.end(); }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

// Declaration class represents a variable declaration with an initializer in the AST
class Declaration : public Program
{
  using VarVector = llvm::SmallVector<llvm::StringRef, 8>;
  using ValueVector = llvm::SmallVector<Expr *, 8>;
  VarVector Vars;                           // Stores the list of variables
  ValueVector Values;                       // Stores the list of initializers

public:
  // Declaration(llvm::SmallVector<llvm::StringRef, 8> Vars, Expr *E) : Vars(Vars), E(E) {}
  Declaration(llvm::SmallVector<llvm::StringRef, 8> Vars, llvm::SmallVector<Expr *, 8> Values) : Vars(Vars), Values(Values) {}

  VarVector::const_iterator varBegin() { return Vars.begin(); }

  VarVector::const_iterator varEnd() { return Vars.end(); }

  ValueVector::const_iterator valBegin() { return Values.begin(); }

  ValueVector::const_iterator valEnd() { return Values.end(); }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};


// Final class represents a Final in the AST (either an identifier or a number)
class Final : public Expr
{
public:
  enum ValueKind
  {
    Ident,
    Number
  };

private:
  ValueKind Kind;                            // Stores the kind of Final (identifier or number)
  llvm::StringRef Val;                       // Stores the value of the Final

public:
  Final(ValueKind Kind, llvm::StringRef Val) : Kind(Kind), Val(Val) {}

  ValueKind getKind() { return Kind; }

  llvm::StringRef getVal() { return Val; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

// BinaryOp class represents a binary operation in the AST (plus, minus, multiplication, division)
class BinaryOp : public Expr
{
public:
  enum Operator
  {
    Plus,
    Plus_Plus,   //Hanie
    Minus,
    Mul,
    Div,
    Mod,
    Exp
  };

private:
  Expr *Left;                               // Left-hand side expression
  Expr *Right;                              // Right-hand side expression
  Operator Op;                              // Operator of the binary operation

public:
  BinaryOp(Operator Op, Expr *L, Expr *R) : Op(Op), Left(L), Right(R) {}

  Expr *getLeft() { return Left; }

  Expr *getRight() { return Right; }

  Operator getOperator() { return Op; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

// Assignment class represents an assignment expression in the AST
class Assignment : public Program
{
  public:
  enum AssignKind
  {
    Assign,         // =
    Minus_assign,   // -=
    Plus_assign,    // +=
    Star_assign,    // *=
    Slash_assign,   // /=
    Mod_assign,     // %=
    Exp_assign,     // ^=
    ADD_Assign,     // ADD x y z (x = y + z)  //reza
    SUB_Assign,     // SUB x y z (x = y - z)  //reza
    MUL_Assign,     // MUL x y z (x = y * z)  //reza
    DIV_Assign,     // DIV x y z (x = y / z)  //reza
    MOD_Assign,     // MOD x y z (x = y % z)  //reza
    INC_Assign,     // INC x (x++)            //reza
    DEC_Assign,     // DEC x (x--)            //reza
    PLE_Assign,     // PLE x y (x = x + y)   //reza
    MIE_Assign,     // MIE x y (x = x - y)   //reza
    AND_Assign,     // AND x y z (x = y & z) //reza
    OR_Assign       // OR x y z (x = y | z)  //reza
};
private:
  Final *Left;                             // Left-hand side Final (identifier)
  Expr *Right;                              // Right-hand side expression (for binary ops)
  Final *Right2;                            // Second right operand (for ADD, SUB, etc.)
  Final *Right3;                             // Third right operand (for ADD, SUB, MUL, DIV, MOD, AND, OR)
  AssignKind AK;                            // Kind of assignment

public:
  Assignment(Final *L, Expr *R, AssignKind AK) : Left(L), Right(R), Right2(nullptr), Right3(nullptr), AK(AK) {}
  Assignment(Final *L, Final *R1, Final *R2, AssignKind AK) : Left(L), Right(nullptr), Right2(R1), Right3(R2), AK(AK) {} // for ADD, SUB, MUL, DIV, MOD, AND, OR
  Assignment(Final *L, Final *R1, AssignKind AK) : Left(L), Right(nullptr), Right2(R1), Right3(nullptr), AK(AK) {} // for PLE, MIE
  Assignment(Final *L, AssignKind AK) : Left(L), Right(nullptr), Right2(nullptr), Right3(nullptr), AK(AK) {} // for INC, DEC

  Final *getLeft() { return Left; }

  Expr *getRight() { return Right; }
  
  Final *getRight2() { return Right2; }
  
  Final *getRight3() { return Right3; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

// Comparison class represents a comparison expression in the AST
class Comparison : public Logic
{
  public:
  enum Operator
  {
    Equal,          // ==
    Not_equal,      // !=
    Greater,        // >
    Less,           // <
    Greater_equal,  // >=
    Less_equal      // <=
  };
    
private:
  Expr *Left;                                // Left-hand side expression
  Expr *Right;                               // Right-hand side expression
  Operator Op;                               // Kind of assignment

public:
  Comparison(Expr *L, Expr *R, Operator Op) : Left(L), Right(R), Op(Op) {}

  Expr *getLeft() { return Left; }

  Expr *getRight() { return Right; }

  Operator getOperator() { return Op; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

// LogicalExpr class represents a logical expression in the AST
class LogicalExpr : public Logic
{
  public:
  enum Operator
  {
    And,          // &&
    Or,           // ||
  };

private:
  Logic *Left;                                // Left-hand side expression
  Logic *Right;                               // Right-hand side expression
  Operator Op;                                     // Kind of assignment

public:
  LogicalExpr(Logic *L, Logic *R, Operator Op) : Left(L), Right(R), Op(Op) {}

  Logic *getLeft() { return Left; }

  Logic *getRight() { return Right; }

  Operator getOperator() { return Op; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

// Hana

class MathFunc : public Expr
{
public:
  MathFunc() {}
};

class ToInt : public MathFunc
{
private:
  Expr *Value ;                 

public:
  ToInt(Expr *V) : Value(V) {}

  Expr *getValue() { return Value; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class ToFloat : public MathFunc
{
  Expr *Value;

public:
  ToFloat(Expr *V) : Value(V) {}

  Expr *getValue() { return Value; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class ToBool : public MathFunc
{
  Expr *Value;

public:
  ToBool(Expr *V) : Value(V) {}

  Expr *getValue() { return Value; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class Abs : public MathFunc
{
  Expr *Value;

public:
  Abs(Expr *V) : Value(V) {}

  Expr *getValue() { return Value; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class Length : public Expr
{
  Expr *Array;

public:
  Length(Expr *Arr) : Array(Arr) {}

  Expr *getArray() { return Array; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class Max : public Expr
{
  Expr *Array;

public:
  Max(Expr *Arr) : Array(Arr) {}

  Expr *getArray() { return Array; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class Index : public Expr
{
  Expr *Array;
  Expr *Position;

public:
  Index(Expr *Arr, Expr *Pos) : Array(Arr), Position(Pos) {}

  Expr *getArray() { return Array; }

  Expr *getPosition() { return Position; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class Find : public Expr
{
  Expr *Array;
  Logic *Condition;

public:
  Find(Expr *Arr, Logic *Cond) : Array(Arr), Condition(Cond) {}

  Expr *getArray() { return Array; }

  Logic *getCondition() { return Condition; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class RangeComprehension : public Expr
{
  Expr *GeneratorExpr;   // expr
  Final *LoopVar;        // Ident
  Expr *Array;           // arr
  Logic *Condition;      // logicalExpr (nullable)

public:
  RangeComprehension(Expr *Gen, Final *Var, Expr *Arr, Logic *Cond = nullptr)
      : GeneratorExpr(Gen), LoopVar(Var), Array(Arr), Condition(Cond) {}

  Expr *getGeneratorExpr() { return GeneratorExpr; }
  Final *getLoopVar() { return LoopVar; }
  Expr *getArray() { return Array; }
  Logic *getCondition() { return Condition; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

//Hana


//Hanie
class ForStmt : public Program 
{
using assignmentsVector = llvm::SmallVector<Assignment *, 8>;
private:
  Assignment *Init;         
  Logic *Cond;              
  Assignment *Step;              
  assignmentsVector Body;    

public:
  ForStmt(Assignment *Init, Logic *Cond, Assignment  *Step,
        llvm::SmallVector<Assignment *, 8> Body)
      : Init(Init), Cond(Cond), Step(Step), Body(Body) {}

  Assignment *getInit() { return Init; }
  Logic *getCond() { return Cond; }
  Assignment *getStep() { return Step; }
  
  assignmentsVector &getAssignments() { return Body; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class ForeachStmt : public Program
{
  using assignmentsVector = llvm::SmallVector<Assignment *, 8>;

private:
  Final *LoopVar;          
  Expr *Array;        
  assignmentsVector Body;  

public:
  ForeachStmt(Final *Var, Expr *Array,
              llvm::SmallVector<Assignment *, 8> Body)
      : LoopVar(Var), Array(Array), Body(Body) {}

  Final *getLoopVar() { return LoopVar; }
  Expr *getArray() { return Array; }
  
  assignmentsVector &getAssignments() { return Body; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};


class IterStmt : public Program
{
  using assignmentsVector = llvm::SmallVector<Assignment*, 8>;

private:
  Assignment *Init;   // i = 0
  Logic *Cond;        // i < n
  Assignment *Step;   // i = i++
  assignmentsVector Body;

public:
  IterStmt(Assignment *Init,
           Logic *Cond,
           Assignment *Step,
            llvm::SmallVector<Assignment*, 8> Body)
      : Init(Init), Cond(Cond), Step(Step), Body(Body) {}

  Assignment* getInit() { return Init; }
  Logic* getCond() { return Cond; }
  Assignment* getStep() { return Step; }
 
  assignmentsVector &getAssignments() { return Body; }
 

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class IfStmt : public AST
{
    using assignmentsVector = llvm::SmallVector<Assignment *, 8>;
    using ElifVector        = llvm::SmallVector<elifStmt *, 8>;

private:
    Logic *Cond;                  
    assignmentsVector IfBody;     
    ElifVector Elifs;           
    ElseStmt *ElseBlock;         

public:
    IfStmt(
        Logic *Cond,
        llvm::SmallVector<Assignment *, 8> IfBody,
        llvm::SmallVector<elifStmt *, 8>; Elifs = {},
        ElseStmt *ElseBlock = nullptr
    )
        : Cond(Cond),
          IfBody(IfBody),
          Elifs(Elifs),
          ElseBlock(ElseBlock) {}

    Logic *getCond() { return Cond; }
    assignmentsVector &getIfBody() { return IfBody; }
    ElifVector &getElifs() { return Elifs; }
    ElseStmt *getElse() { return ElseBlock; }

    virtual void accept(ASTVisitor &V) override {
        V.visit(*this);
    }
};

class ElseifStmt : public AST
{
    using assignmentsVector = llvm::SmallVector<Assignment *, 8>;

private:
    Logic *Cond;
    assignmentsVector Assignments;

public:
    ElseifStmt(Logic *Cond, llvm::SmallVector<Assignment *, 8> Assignments)
        : Cond(Cond), Assignments(Assignments) {}

    Logic *getCond() { return Cond; }
    assignmentsVector &getAssignments() { return Assignments; }

    virtual void accept(ASTVisitor &V) override {
        V.visit(*this);
    }
};

class ElseStmt : public AST
{
    using assignmentsVector = llvm::SmallVector<Assignment *, 8>;

private:
    assignmentsVector Assignments;   

public:
    ElseStmt(llvm::SmallVector<Assignment *, 8> Assignments)
        : Assignments(Assignments) {}

    assignmentsVector &getAssignments() { return Assignments; }

    virtual void accept(ASTVisitor &V) override {
        V.visit(*this);
    }
};

//Hanie

//reza
class PrintStmt : public Program
{
private:
  Expr *Value;                              // Expression to print

public:
  PrintStmt(Expr *V) : Value(V) {}

  Expr *getValue() { return Value; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class CaseStmt : public AST
{
  using assignmentsVector = llvm::SmallVector<Assignment *, 8>;

private:
  Expr *CaseValue;                          // Value to match
  assignmentsVector Assignments;            // Statements in this case
  bool HasBreak;                            // Whether case has break

public:
  CaseStmt(Expr *Val, llvm::SmallVector<Assignment *, 8> Assigns, bool Break = false)
      : CaseValue(Val), Assignments(Assigns), HasBreak(Break) {}

  Expr *getCaseValue() { return CaseValue; }
  
  bool getHasBreak() { return HasBreak; }

  assignmentsVector::const_iterator begin() { return Assignments.begin(); }
  assignmentsVector::const_iterator end() { return Assignments.end(); }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class MatchStmt : public Program
{
  using caseVector = llvm::SmallVector<CaseStmt *, 8>;
  using assignmentsVector = llvm::SmallVector<Assignment *, 8>;

private:
  Expr *MatchExpr;                          // Expression to match
  caseVector Cases;                          // List of case statements
  assignmentsVector DefaultAssignments;     // Default case assignments
  bool HasDefault;                          // Whether default case exists
  bool DefaultHasBreak;                     // Whether default has break

public:
  MatchStmt(Expr *Expr, llvm::SmallVector<CaseStmt *, 8> Cases,
            llvm::SmallVector<Assignment *, 8> Default = llvm::SmallVector<Assignment *, 8>(),
            bool HasDef = false, bool DefBreak = false)
      : MatchExpr(Expr), Cases(Cases), DefaultAssignments(Default),
        HasDefault(HasDef), DefaultHasBreak(DefBreak) {}

  Expr *getMatchExpr() { return MatchExpr; }

  caseVector::const_iterator begin() { return Cases.begin(); }
  caseVector::const_iterator end() { return Cases.end(); }

  assignmentsVector::const_iterator beginDefault() { return DefaultAssignments.begin(); }
  assignmentsVector::const_iterator endDefault() { return DefaultAssignments.end(); }

  bool getHasDefault() { return HasDefault; }
  bool getDefaultHasBreak() { return DefaultHasBreak; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};
//reza

#endif