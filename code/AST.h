#ifndef AST_H
#define AST_H

#include "llvm/ADT/SmallVector.h"
#include "llvm/ADT/StringRef.h"

// Forward declarations of classes used in the AST
class AST;
class Expr;
class Program;
class STMs;
class Declaration;
class Final;
class BinaryOp;
class Assignment;
class Logic;
class Comparison;
class LogicalExpr;
class PrintStmt;        
class MatchStmt;        
class CaseStmt;         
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
class IfStmt;
class ElseIfStmt;
class ElseStmt;
class ForStmt;
class ForeachStmt;
class IterStmt;
class ArrayIteration;

// ASTVisitor class defines a visitor pattern to traverse the AST
class ASTVisitor
{
public:
  // Virtual visit functions for each AST node type
  virtual void visit(AST &) {}                         // Visit the base AST node
  virtual void visit(Expr &) {}                        // Visit the expression node
  virtual void visit(Program &) {}                     // Visit the group of expressions node
  virtual void visit(STMs &) = 0;                      // Visit the STMs node
  virtual void visit(Final &) = 0;                     // Visit the Final node
  virtual void visit(BinaryOp &) = 0;                  // Visit the binary operation node
  virtual void visit(Assignment &) = 0;                // Visit the assignment expression node
  virtual void visit(Declaration &) = 0;               // Visit the variable declaration node
  virtual void visit(Logic &) {}                       // Visit the Logic node
  virtual void visit(Comparison &) = 0;                // Visit the Comparison node
  virtual void visit(LogicalExpr &) = 0;         // Visit the LogicalExpr node
  virtual void visit(ToInt &) = 0;                     // Visit the ToInt node                 
  virtual void visit(ToFloat &) = 0;                   // Visit the ToFloat node               
  virtual void visit(ToBool &) = 0;                    // Visit the ToBool node                
  virtual void visit(Abs &) = 0;                       // Visit the Abs node                   
  virtual void visit(Length &) = 0;                    // Visit the Length node              
  virtual void visit(Max &) = 0;                       // Visit the Max node                   
  virtual void visit(Index &) = 0;                     // Visit the Index node                 
  virtual void visit(Find &) = 0;                      // Visit the Find node                  
  virtual void visit(RangeComprehension &) = 0;        // Visit the RangeComprehension node    
  virtual void visit(ForStmt &) = 0;                   //visit the ForStmt node              
  virtual void visit(ForeachStmt &) = 0;               // visit the ForeachStmt node         
  virtual void visit(IfStmt &) = 0;                    // Visit the IfStmt node              
  virtual void visit(IterStmt &) = 0;                  // Visit the IterStmt node            
  virtual void visit(ElseIfStmt &) = 0;                // Visit the elifStmt node            
  virtual void visit(ElseStmt &) = 0;                  // Visit the elseStmt node            
  virtual void visit(ArrayIteration &) = 0;            // visit the ArrayIteration node
  virtual void visit(PrintStmt &) = 0;                 // visit the PrintStmt node          
  virtual void visit(MatchStmt &) = 0;                 // visit the MatchStmt node          
  virtual void visit(CaseStmt &) = 0;                  // visit the CaseStmt node           

};

// AST class serves as the base class for all AST nodes
#include <iostream>
#include <atomic>
#include <nlohmann/json.hpp> 

class AST 
{
  protected:
    const char* NodeTypeName;

  public:
    AST(const char* name) : NodeTypeName(name) {
        static std::atomic<int> nodeCount{0};
        nodeCount++;
        std::cout << "Created AST node #" << nodeCount.load()
                  << " of type " << NodeTypeName << std::endl;
    }

    virtual void accept(ASTVisitor &V) = 0;
    virtual nlohmann::json toJson() const = 0;
    virtual ~AST() {}
};

// Expr class represents an expression in the AST
class Expr : public AST
{
  public:
    Expr() : AST("Expr") {}
    Expr(const char* name) : AST(name) {}  
};

class Logic : public Expr
{
  public:
    Logic() : Expr("Logic") {}
    Logic(const char* name) : Expr(name) {}  
};

// Program class represents a group of expressions in the AST
class Program : public AST
{
  using dataVector = llvm::SmallVector<AST *>;

  private:
    dataVector data;                          // Stores the list of expressions

  public:
  Program(llvm::SmallVector<AST *> data) : data(data) , AST("Program") {}
  Program() : AST("Program") {}
  Program(const char* name) : AST(name) {}  

  llvm::SmallVector<AST *> getdata() { return data; }

  dataVector::const_iterator begin() { return data.begin(); }

  dataVector::const_iterator end() { return data.end(); }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }

  virtual nlohmann::json toJson() const override {
        nlohmann::json j;
        j["type"] = NodeTypeName;
        j["nodes"] = nlohmann::json::array();
        for (auto node : data) {
            j["nodes"].push_back(node->toJson());
        }
        return j;
    }
};

class STMs : public Program 
{
  private:
    std::vector<Program*> statements;

  public:
    STMs() : Program("STMs") {}

    void add(Program* stmt) {
        statements.push_back(stmt);
    }

    const std::vector<Program*>& getStatements() const {
        return statements;
    }

    size_t size() const { return statements.size(); }

    virtual void accept(ASTVisitor &V) override {
        V.visit(*this);
    }

    virtual ~STMs() {
        for (auto s : statements)
            delete s;
    }

    virtual nlohmann::json toJson() const override {
      nlohmann::json j;
      j["type"] = NodeTypeName;
      j["statements"] = nlohmann::json::array();
      for (auto stmt : statements) {
          j["statements"].push_back(stmt->toJson());
      }
      return j;
  }
};

// Declaration class represents a variable declaration with an initializer in the AST
class Declaration : public Program
{
  public:
    enum class Type
    {
      Int,
      Float,
      Bool,
      Array
    };

  private:
    llvm::StringRef Name;
    Type VarType;
    Expr *Initializer = nullptr;
    std::vector<Expr *> ArrayInitializer;

  public:
    Declaration(llvm::StringRef N, Type T) : Name(N), VarType(T), Initializer(nullptr) , Program("Declaration") {}
    Declaration(llvm::StringRef N, Type T, Expr *Init) : Name(N), VarType(T), Initializer(Init) , Program("Declaration") {}
    Declaration(llvm::StringRef N, std::vector<Expr *> Init) : Name(N), VarType(Type::Array), ArrayInitializer(Init) , Program("Declaration") {}

    llvm::StringRef getName() const { return Name; }
    Type getVarType() const { return VarType; }

    Expr *getInitializer() const { return Initializer; }
    const std::vector<Expr *> &getArrayInitializer() const { return ArrayInitializer; }

    void accept(ASTVisitor &V)override {
      V.visit(*this);
    }

    
    virtual nlohmann::json toJson() const override {
      nlohmann::json j;

      j["type"] = NodeTypeName;
      j["name"] = Name.str();
      switch (VarType) {
          case Type::Int:   j["varType"] = "int";   break;
          case Type::Float: j["varType"] = "float"; break;
          case Type::Bool:  j["varType"] = "bool";  break;
          case Type::Array: j["varType"] = "array"; break;
      }

      if (Initializer != nullptr) {
          j["initializer"] = Initializer->toJson();
      }
      else if (!ArrayInitializer.empty()) {
          nlohmann::json arr = nlohmann::json::array();
          for (auto *expr : ArrayInitializer) {
              arr.push_back(expr->toJson());
          }
          j["initializer"] = arr;
      }
      else {
          j["initializer"] = nullptr;
      }

      return j;
  }
};

// Represents array access in your grammar: Identifier "[" expr "]"
class ArrayIteration : public Expr
{
  private:
    llvm::StringRef ArrayName;
    Expr *IndexExpr;

  public:
    ArrayIteration(llvm::StringRef Name, Expr *Index) : ArrayName(Name), IndexExpr(Index) , Expr("Array Iteration") {}

    llvm::StringRef getArrayName() const { return ArrayName; }
    Expr *getIndexExpr() const { return IndexExpr; }

    void accept(ASTVisitor &V) override {
      V.visit(*this);
    }
    virtual nlohmann::json toJson() const override {
      nlohmann::json j;
      j["type"] = NodeTypeName;
      j["ArrayName"] = ArrayName.str();
      if (IndexExpr) j["IndexExpr"] = IndexExpr->toJson();
      return j;
  }

};

// Final class represents a Final in the AST (either an identifier or a number)
class Final : public Expr
{
  public:
    enum ValueKind
    {
        Ident,     
        NumberInt,
        NumberFloat,
        Boolean,
        Func,       
        Paren, 
        PrefixPlusPlus,
        PrefixMinusMinus,
        PostfixPlusPlus,
        PostfixMinusMinus,
        None
    };

  private:
    ValueKind Kind = None;
    llvm::StringRef Val;  
    Expr* Arg1 = nullptr;
    Expr* Arg2 = nullptr;

  public:
  
    // Identifier, number, boolean
    Final(ValueKind K, llvm::StringRef V)
        : Kind(K), Val(V) , Expr("Final") {}

    // Parentheses
    Final(Expr* inner)
        : Kind(Paren), Arg1(inner) , Expr("Final") {}

    // Functions with 1 argument (abs, to_int, length, max)
    Final(llvm::StringRef name, Expr* A1)
        : Kind(Func), Val(name), Arg1(A1) , Expr("Final") {}

    // Functions with 2 arguments (index, find)
    Final(llvm::StringRef name, Expr* A1, Expr* A2)
        : Kind(Func), Val(name), Arg1(A1), Arg2(A2) , Expr("Final") {}

    Final(ValueKind K, Expr* inner) {
      if (K == PrefixPlusPlus || K == PrefixMinusMinus || K == PostfixPlusPlus || K == PostfixMinusMinus)
    {
        Kind = K;
        Arg1 = inner;
        Expr::NodeTypeName = "Final";
    }
  }

    ValueKind getKind() { return Kind; }
    llvm::StringRef getVal() { return Val; }

    Expr* getArg1() { return Arg1; }
    Expr* getArg2() { return Arg2; }

    virtual void accept(ASTVisitor& V) override
    {
      V.visit(*this);
    }

    virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    j["Kind"] = static_cast<int>(Kind);
    j["Val"] = Val.str();
    if (Arg1) j["Arg1"] = Arg1->toJson();
    if (Arg2) j["Arg2"] = Arg2->toJson();
    return j;
  }

};

// BinaryOp class represents a binary operation in the AST (plus, minus, multiplication, division)
class BinaryOp : public Expr
{
  public:
    enum Operator
    {
      Plus,
      Minus,
      Mul,
      Div,
      Mod,
      Exp,
      And,
      Or
    };

  private:
    Expr *Left;                               // Left-hand side expression
    Expr *Right;                              // Right-hand side expression
    Operator Op;                              // Operator of the binary operation

  public:
  BinaryOp(Operator Op, Expr *L, Expr *R) : Op(Op), Left(L), Right(R) , Expr("BinaryOp") {}

  Expr *getLeft() { return Left; }

  Expr *getRight() { return Right; }

  Operator getOperator() { return Op; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }

  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    j["Operator"] = static_cast<int>(Op);
    if (Left) j["Left"] = Left->toJson();
    if (Right) j["Right"] = Right->toJson();
    return j;
  }

};

// Assignment class represents an assignment expression in the AST
class Assignment : public Program
{
  public:
    enum AssignKind
    {
      Assign,         // =
      ADD_Assign,     // ADD x y z (x = y + z) 
      SUB_Assign,     // SUB x y z (x = y - z) 
      MUL_Assign,     // MUL x y z (x = y * z) 
      DIV_Assign,     // DIV x y z (x = y / z) 
      MOD_Assign,     // MOD x y z (x = y % z) 
      INC_Assign,     // INC x (x++)           
      DEC_Assign,     // DEC x (x--)           
      PLE_Assign,     // PLE x y (x = x + y)  
      MIE_Assign,     // MIE x y (x = x - y)  
      AND_Assign,     // AND x y z (x = y & z)
      OR_Assign,       // OR x y z (x = y | z) 
    };
  private:
    Final *Left;                             // Left-hand side Final (identifier)
    Expr *Right;                              // Right-hand side expression (for binary ops)
    Final *Right2;                            // Second right operand (for ADD, SUB, etc.)
    Final *Right3;                             // Third right operand (for ADD, SUB, MUL, DIV, MOD, AND, OR)
    AssignKind AK;                            // Kind of assignment

  public:
  Assignment(Final *L, Expr *R, AssignKind AK) : Left(L), Right(R), Right2(nullptr), Right3(nullptr), AK(AK) , Program("Assignment") {}
  Assignment(Final *L, Final *R1, Final *R2, AssignKind AK) : Left(L), Right(nullptr), Right2(R1), Right3(R2), AK(AK) , Program("Assignment") {} // for ADD, SUB, MUL, DIV, MOD, AND, OR
  Assignment(Final *L, Final *R1, AssignKind AK) : Left(L), Right(nullptr), Right2(R1), Right3(nullptr), AK(AK) , Program("Assignment") {} // for PLE, MIE
  Assignment(Final *L, AssignKind AK) : Left(L), Right(nullptr), Right2(nullptr), Right3(nullptr), AK(AK) , Program("Assignment") {} // for INC, DEC

  Final *getLeft() { return Left; }

  Expr *getRight() { return Right; }
  
  Final *getRight2() { return Right2; }
  
  Final *getRight3() { return Right3; }

  AssignKind getValueKind(){ return AK;}

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }

  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (Left) j["Left"] = Left->toJson();
    if (Right) j["Right"] = Right ? Right->toJson() : nullptr;
    if (Right2) j["Right2"] = Right2 ? Right2->toJson() : nullptr;
    if (Right3) j["Right3"] = Right3 ? Right3->toJson() : nullptr;
    j["AK"] = static_cast<int>(AK);
    return j;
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
      Less_equal,     // <=
      None
    };
      
  private:
    Expr *Left;                                // Left-hand side expression
    Expr *Right;                               // Right-hand side expression
    Operator Op;                               // Kind of assignment

  public:
  Comparison(Expr *L, Expr *R, Operator Op) : Left(L), Right(R), Op(Op) , Logic("Comparison") {}
  Comparison(Expr* single) : Left(single), Right(nullptr), Op(None)  , Logic("Comparison") {}

  Expr *getLeft() { return Left; }

  Expr *getRight() { return Right; }

  Operator getOperator() { return Op; }

  bool isSingle() const { return Op == None; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }

  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    j["Operator"] = static_cast<int>(Op);
    if (Left) j["Left"] = Left->toJson();
    if (Right) j["Right"] = Right->toJson();
    return j;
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
      None
    };

  private:
    Logic *Left;                                // Left-hand side expression
    Logic *Right;                               // Right-hand side expression
    Operator Op;                                     // Kind of assignment

  public:
  LogicalExpr(Logic *L, Logic *R, Operator Op) : Left(L), Right(R), Op(Op) , Logic("Logical Expr") {}
  LogicalExpr(Logic* single) : Left(single), Right(nullptr), Op(None) , Logic("Logical Expr") {}

  Logic *getLeft() { return Left; }

  Logic *getRight() { return Right; }

  Operator getOperator() { return Op; }

  bool isSingle() const { return Op == None; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }

  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    j["Operator"] = static_cast<int>(Op);
    if (Left) j["Left"] = Left->toJson();
    if (Right) j["Right"] = Right->toJson();
    return j;
  }

};

class MathFunc : public Expr
{
  public:
  MathFunc() : Expr("Math Func") {}
  MathFunc(const char* name) : Expr(name) {}  
};

class ToInt : public MathFunc
{
  private:
    Expr *Value ;                 

  public:
  ToInt(Expr *V) : Value(V) , MathFunc("To Int") {}

  Expr *getValue() { return Value; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }

  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (Value) j["Value"] = Value->toJson();
    return j;
  }

};

class ToFloat : public MathFunc
{
  Expr *Value;

  public:
  ToFloat(Expr *V) : Value(V) , MathFunc("To Float") {}

  Expr *getValue() { return Value; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (Value) j["Value"] = Value->toJson();
    return j;
  }
};

class ToBool : public MathFunc
{
  Expr *Value;

  public:
  ToBool(Expr *V) : Value(V) , MathFunc("To Bool") {}

  Expr *getValue() { return Value; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (Value) j["Value"] = Value->toJson();
    return j;
  }
};

class Abs : public MathFunc
{
  Expr *Value;

  public:
  Abs(Expr *V) : Value(V) , MathFunc("Abs") {}

  Expr *getValue() { return Value; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (Value) j["Value"] = Value->toJson();
    return j;
  }
};

class ArrayFunc : public Expr
{
  public:
  ArrayFunc() : Expr("Array Func") {}
  ArrayFunc(const char* name) : Expr(name) {}  
};

class Length : public ArrayFunc
{
  Expr *Array;

  public:
  Length(Expr *Arr) : Array(Arr) , ArrayFunc("Length") {}

  Expr *getArray() { return Array; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (Array) j["Array"] = Array->toJson();
    return j;
  }
};

class Max : public ArrayFunc
{
  Expr *Array;

  public:
  Max(Expr *Arr) : Array(Arr) , ArrayFunc("Max") {}

  Expr *getArray() { return Array; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
  virtual nlohmann::json toJson() const override {
      nlohmann::json j;
      j["type"] = NodeTypeName;
      if (Array) j["Array"] = Array->toJson();
      return j;
  }
};

class Index : public ArrayFunc
{
  Expr *Array;
  Expr *Position;

  public:
  Index(Expr *Arr, Expr *Pos) : Array(Arr), Position(Pos) , ArrayFunc("Index") {}

  Expr *getArray() { return Array; }

  Expr *getPosition() { return Position; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (Array) j["Array"] = Array->toJson();
    if (Position) j["Position"] = Position->toJson();
    return j;
  }
};

class Find : public ArrayFunc
{
  Expr *Array;
  Logic *Condition;

  public:
  Find(Expr *Arr, Logic *Cond) : Array(Arr), Condition(Cond) , ArrayFunc("Find") {}

  Expr *getArray() { return Array; }

  Logic *getCondition() { return Condition; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (Array) j["Array"] = Array->toJson();
    if (Condition) j["Condition"] = Condition->toJson();
    return j;
  }
};

class RangeComprehension : public ArrayFunc
{
  Expr *GeneratorExpr;   // expr
  Final *LoopVar;        // Ident
  Expr *Array;           // arr
  Logic *Condition;      // logicalExpr (nullable)

  public:
  RangeComprehension(Expr *Gen, Final *Var, Expr *Arr, Logic *Cond = nullptr)
      : GeneratorExpr(Gen), LoopVar(Var), Array(Arr), Condition(Cond) , ArrayFunc("Range Comprehension") {}
  Expr *getGeneratorExpr() { return GeneratorExpr; }
  Final *getLoopVar() { return LoopVar; }
  Expr *getArray() { return Array; }
  Logic *getCondition() { return Condition; }

  virtual void accept(ASTVisitor &V) override
  {
    V.visit(*this);
  }
  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (GeneratorExpr) j["GeneratorExpr"] = GeneratorExpr->toJson();
    if (LoopVar) j["LoopVar"] = LoopVar->toJson();
    if (Array) j["Array"] = Array->toJson();
    if (Condition) j["Condition"] = Condition->toJson();
    return j;
  }
};

class ForStmt : public Program 
{
  private:
    Program* Init; 
    Logic* Condition;
    Assignment* Update;
    STMs* Body;

  public:
    ForStmt(Program* init, Logic* cond, Assignment* upd, STMs* body)
        : Init(init), Condition(cond), Update(upd), Body(body) , Program("ForStmt") {}

    Program* getInit() { return Init; }
    Logic* getCondition() { return Condition; }
    Assignment* getUpdate() { return Update; }
    STMs* getBody() { return Body; }

    virtual void accept(ASTVisitor& V) override {
        V.visit(*this);
    }

    virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (Init) j["Init"] = Init->toJson();
    if (Condition) j["Condition"] = Condition->toJson();
    if (Update) j["Update"] = Update->toJson();
    if (Body) j["Body"] = Body->toJson();
    return j;
  }
};

class ForeachStmt : public Program
{
  private:
    std::string iterator;   
    std::string array;
    STMs* body;  
  public:
    ForeachStmt(const std::string& iter, const std::string& coll, STMs* stmts)
        : iterator(iter), array(coll), body(stmts) , Program("ForeachStmt") {}

    std::string getIterator(){return iterator;}
    std::string getArray(){return array;}
    STMs *getBody(){return body;}

    virtual void accept(ASTVisitor &V) override {
      V.visit(*this);
    }
    virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    j["Iterator"] = iterator;
    j["Array"] = array;
    if (body) j["Body"] = body->toJson();
    return j;
  }
};

class ElseStmt : public Program
{
  private:
    STMs* body;

  public:
    ElseStmt(STMs* body) : body(body) , Program("ElseStmt") {}
    STMs *getBody() { return body; }

    virtual void accept(ASTVisitor &V) override {
        V.visit(*this);
    }
    virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (body) j["Body"] = body->toJson();
    return j;
  }
};

class ElseIfStmt : public Program
{
  private:
    Logic *condition;
    STMs* body;

  public:
    ElseIfStmt(Logic *Cond,STMs *Assignments) : condition(Cond), body(Assignments) , Program("ElseIfStmt") {}

    Logic *getCondition() { return condition; }
    STMs *getBody() { return body; }

    virtual void accept(ASTVisitor &V) override {
      V.visit(*this);
    }
    virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (condition) j["Condition"] = condition->toJson();
    if (body) j["Body"] = body->toJson();
    return j;
  }
};

class IfStmt : public Program
{
  private:
    Logic *condition;                  
    STMs *IfBody;     
    std::vector<ElseIfStmt*> elseIfs;          
    STMs *ElseBlock;         

  public:
  IfStmt(Logic* cond, STMs* thenBr) : condition(cond), IfBody(thenBr), ElseBlock(nullptr) , Program("IfStmt") {}

  void addElseIf(ElseIfStmt* elseifStmt)
  {
    elseIfs.push_back(elseifStmt);
  }

  void setElse(STMs* elseBr) 
  {
    ElseBlock = elseBr;
  }

  Logic *getCondition() { return condition; }
  STMs *getIfBody() { return IfBody; }
  std::vector<ElseIfStmt*> &getEleseIfs() { return elseIfs; }
  STMs *getElse() { return ElseBlock; }

  virtual void accept(ASTVisitor &V) override {
      V.visit(*this);
  }
  virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (condition) j["Condition"] = condition->toJson();
    if (IfBody) j["IfBody"] = IfBody->toJson();
    
    nlohmann::json elseifArray = nlohmann::json::array();
    for(auto e : elseIfs) elseifArray.push_back(e->toJson());
    j["ElseIfs"] = elseifArray;

    if (ElseBlock) j["Else"] = ElseBlock->toJson();
    return j;
  }
};

class PrintStmt : public Program
{
  private:
    Expr *Value;                      

  public:
    PrintStmt(Expr *V) : Value(V) , Program("PrintStmt") {}

    Expr *getValue() { return Value; }

    virtual void accept(ASTVisitor &V) override
    {
      V.visit(*this);
    }

    virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    if (Value) j["Value"] = Value->toJson();
    return j;
  }
};

class CaseStmt : public Program 
{
  public:
    enum class ValueType { 
      Int,
      Float, 
      Bool, 
      Identifier 
    };

  private:
    ValueType type;
    std::string identifier;
    int intValue;
    float floatValue;
    bool boolValue;
    Program* body; 

  public:
    CaseStmt(int v, Program* b) : type(ValueType::Int), intValue(v), body(b) , Program("CaseStmt") {}
    CaseStmt(float v, Program* b) : type(ValueType::Float), floatValue(v), body(b) , Program("CaseStmt") {}
    CaseStmt(bool v, Program* b) : type(ValueType::Bool), boolValue(v), body(b) , Program("CaseStmt") {}
    CaseStmt(const std::string& id, Program* b) : type(ValueType::Identifier), identifier(id), body(b) , Program("CaseStmt") {}

    ValueType getType() const { return type; }
    int getInt() const { return intValue; }
    float getFloat() const { return floatValue; }
    bool getBool() const { return boolValue; }
    std::string getIdentifier() const { return identifier; }
    Program* getBody() const { return body; }

    virtual void accept(ASTVisitor& V) override {
        V.visit(*this);
    }

    virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;
    j["ValueType"] = static_cast<int>(type);

    switch(type) {
        case ValueType::Int: j["Value"] = intValue; break;
        case ValueType::Float: j["Value"] = floatValue; break;
        case ValueType::Bool: j["Value"] = boolValue; break;
        case ValueType::Identifier: j["Value"] = identifier; break;
    }

    if (body) j["Body"] = body->toJson();
    return j;
  }
};

class MatchStmt : public Program
{
  private:
    Expr* condition;
    llvm::SmallVector<CaseStmt*, 8> cases;

  public:
    MatchStmt(Expr* cond, const llvm::SmallVector<CaseStmt*, 8>& c)
        : condition(cond), cases(c) , Program("MatchStmt") {}

    Expr* getCondition() const { return condition; }
    const llvm::SmallVector<CaseStmt*, 8>& getCases() const { return cases; }

    virtual void accept(ASTVisitor& V) override {
        V.visit(*this);
    }

    virtual nlohmann::json toJson() const override {
    nlohmann::json j;
    j["type"] = NodeTypeName;

    if (condition) j["Condition"] = condition->toJson();

    nlohmann::json casesArray = nlohmann::json::array();
    for(auto c : cases) casesArray.push_back(c->toJson());
    j["Cases"] = casesArray;

    return j;
  }

    ~MatchStmt() {
      delete condition;
      for(auto c : cases) delete c;
  }
};

#endif