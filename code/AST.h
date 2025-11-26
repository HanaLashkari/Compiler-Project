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
class IterStmt;
class elifStmt;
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
class ForStmt;
class ForeachStmt;
class INC;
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
  virtual void visit(IterStmt &) = 0;                  // Visit the IterStmt node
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
  virtual void visit(INC &) = 0;                      // visit the INC node                      //Hnaie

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
    Exp_assign      // ^=
};
private:
  Final *Left;                             // Left-hand side Final (identifier)
  Expr *Right;                              // Right-hand side expression
  AssignKind AK;                            // Kind of assignment

public:
  Assignment(Final *L, Expr *R, AssignKind AK) : Left(L), Right(R), AK(AK) {}

  Final *getLeft() { return Left; }

  Expr *getRight() { return Right; }

  AssignKind getAssignKind() { return AK; }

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

class elifStmt : public AST
{
using assignmentsVector = llvm::SmallVector<Assignment *, 8>;
assignmentsVector assignments;

private:
  Logic *Cond;

public:
  elifStmt(Logic *Cond, llvm::SmallVector<Assignment *, 8> assignments) : Cond(Cond), assignments(assignments) {}

  Logic *getCond() { return Cond; }

  assignmentsVector::const_iterator begin() { return assignments.begin(); }

  assignmentsVector::const_iterator end() { return assignments.end(); }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }

};

class IfStmt : public Program
{
using assignmentsVector = llvm::SmallVector<Assignment *, 8>;
using elifVector = llvm::SmallVector<elifStmt *, 8>;
assignmentsVector ifAssignments;
assignmentsVector elseAssignments;
elifVector elifStmts;


private:
  Logic *Cond;

public:
  IfStmt(Logic *Cond, llvm::SmallVector<Assignment *, 8> ifAssignments, llvm::SmallVector<Assignment *, 8> elseAssignments, llvm::SmallVector<elifStmt *, 8> elifStmts) : Cond(Cond), ifAssignments(ifAssignments), elseAssignments(elseAssignments), elifStmts(elifStmts) {}

  Logic *getCond() { return Cond; }

  assignmentsVector::const_iterator begin() { return ifAssignments.begin(); }

  assignmentsVector::const_iterator end() { return ifAssignments.end(); }

  assignmentsVector::const_iterator beginElse() { return elseAssignments.begin(); }

  assignmentsVector::const_iterator endElse() { return elseAssignments.end(); }

  elifVector::const_iterator beginElif() { return elifStmts.begin(); }

  elifVector::const_iterator endElif() { return elifStmts.end(); }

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
  using assignmentsVector = llvm::SmallVector<AST*, 8>;

private:
  AST *Initializer;          //  i=0
  Logic *Cond;               //  i < n
  AST *Step;                 //  i++
  assignmentsVector Body;    // بدنه حلقه

public:
  ForStmt(AST *Init, Logic *Cond, AST *Step,
          llvm::SmallVector<AST*, 8> Body)
      : Initializer(Init), Cond(Cond), Step(Step), Body(Body) {}

  AST *getInitializer() { return Initializer; }
  Logic *getCond() { return Cond; }
  AST *getStep() { return Step; }

  assignmentsVector::const_iterator begin() { return Body.begin(); }
  assignmentsVector::const_iterator end()   { return Body.end(); }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class ForeachStmt : public Program
{
  using assignmentsVector = llvm::SmallVector<AST*, 8>;

private:
  Final *LoopVar;          
  Expr *Array;        
  assignmentsVector Body;  

public:
  ForeachStmt(Final *Var, Expr *Array,
              llvm::SmallVector<AST*, 8> Body)
      : LoopVar(Var), Array(Array), Body(Body) {}

  Final *getLoopVar() { return LoopVar; }
  Expr *getArray() { return Array; }

  assignmentsVector::const_iterator begin() { return Body.begin(); }
  assignmentsVector::const_iterator end()   { return Body.end(); }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};

class Inc : public AST
{
private:
    Final *Var;   
public:
    Inc(Final *V) : Var(V) {}

    Final *getVar() { return Var; }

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

  assignmentsVector::const_iterator begin() { return Body.begin(); }
  assignmentsVector::const_iterator end() { return Body.end(); }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
};


//Hanie

#endif