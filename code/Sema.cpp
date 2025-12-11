#include "Sema.h"
#include "AST.h"
#include "llvm/ADT/StringMap.h"
#include "llvm/Support/raw_ostream.h"
#include <string>
#include <iostream>

using llvm::StringRef;

namespace nms
{

  /// ==========================
  ///     نوع‌های داخلی سمنتیک
  /// ==========================
  enum ValueType
  {
    TY_INT,
    TY_FLOAT,
    TY_BOOL,
    TY_ARRAY,
    TY_UNKNOWN
  };

  /// تبدیل Declaration::Type → ValueType
  static ValueType convertType(Declaration::Type T)
  {
    switch (T)
    {
    case Declaration::Type::Int:
      return TY_INT;
    case Declaration::Type::Float:
      return TY_FLOAT;
    case Declaration::Type::Bool:
      return TY_BOOL;
    case Declaration::Type::Array:
      return TY_ARRAY;
    }
    return TY_UNKNOWN;
  }

  /// نوع مقدار literal از داخل Final
  static ValueType inferLiteralType(Final *F)
  {
    if (F->getKind() == Final::Boolean)
      return TY_BOOL;

    if (F->getKind() == Final::NumberInt)
      return TY_INT;

    if (F->getKind() == Final::NumberFloat)
      return TY_FLOAT;

    return TY_UNKNOWN;
  }

  /// اطلاعات هر متغیر
  struct VarInfo
  {
    ValueType type;
    bool isArray;
  };

  /// ==========================
  ///       کلاس چکر سمنتیک
  /// ==========================
  class SemaChecker : public ASTVisitor
  {
    llvm::StringMap<VarInfo> SymTab;
    bool HasError = false;

    void error(const std::string &msg)
    {
      llvm::errs() << "Semantic Error: " << msg << "\n";
      HasError = true;
    }

    void error(const std::string &msg, StringRef name)
    {
      llvm::errs() << "Semantic Error: " << msg << ": " << name << "\n";
      HasError = true;
    }

  public:
    bool hasError() const { return HasError; }

    /// ==========================
    ///         ابزار اصلی
    /// ==========================
    ValueType inferExpr(Expr *E)
    {
      if (!E)
        return TY_UNKNOWN;

      /// Final
      if (auto *F = dynamic_cast<Final *>(E))
      {
        if (F->getKind() == Final::Ident)
        {
          StringRef name = F->getVal();
          auto it = SymTab.find(name);
          if (it == SymTab.end())
          {
            error("Use of undeclared variable", name);
            return TY_UNKNOWN;
          }
          return it->second.type;
        }
        return inferLiteralType(F);
      }

      /// BinaryOp
      if (auto *B = dynamic_cast<BinaryOp *>(E))
      {
        ValueType L = inferExpr(B->getLeft());
        ValueType R = inferExpr(B->getRight());

        /// division/mod by zero
        if (B->getOperator() == BinaryOp::Div ||
            B->getOperator() == BinaryOp::Mod)
        {

          if (auto *RightFinal = dynamic_cast<Final *>(B->getRight()))
          {
            if (RightFinal->getKind() == Final::NumberInt &&
                RightFinal->getVal() == "0")
            {
              error("Division by zero");
            }
            if (RightFinal->getKind() == Final::NumberFloat &&
                (RightFinal->getVal() == "0.0" || RightFinal->getVal() == "0"))
              error("Division by zero");
          }
        }

        /// AND / OR → فقط bool
        if (B->getOperator() == BinaryOp::And || B->getOperator() == BinaryOp::Or)
        {
          if (L != TY_BOOL || R != TY_BOOL)
            error("Logical AND/OR only allowed for bool");
          return TY_BOOL;
        }

        /// عملیات عددی
        if (L == TY_FLOAT || R == TY_FLOAT)
          return TY_FLOAT;
        return TY_INT;
      }

      /// Comparison → bool
      if (auto *C = dynamic_cast<Comparison *>(E))
      {
        inferExpr(C->getLeft());
        inferExpr(C->getRight());
        return TY_BOOL;
      }

      /// LogicalExpr → bool
      if (auto *L = dynamic_cast<LogicalExpr *>(E))
      {
        inferExpr(L->getLeft());
        inferExpr(L->getRight());
        return TY_BOOL;
      }

      /// توابع ریاضی
      if (auto *T = dynamic_cast<ToInt *>(E))
      {
        inferExpr(T->getValue());
        return TY_INT;
      }
      if (auto *T = dynamic_cast<ToFloat *>(E))
      {
        inferExpr(T->getValue());
        return TY_FLOAT;
      }
      if (auto *T = dynamic_cast<ToBool *>(E))
      {
        inferExpr(T->getValue());
        return TY_BOOL;
      }
      if (auto *A = dynamic_cast<Abs *>(E))
      {
        ValueType t = inferExpr(A->getValue());
        if (t != TY_FLOAT && t != TY_INT)
          error("abs() only accepts numeric");
        return t;
      }

      /// طول آرایه → int
      if (auto *L = dynamic_cast<Length *>(E))
      {
        ValueType t = inferExpr(L->getArray());
        if (t != TY_ARRAY)
          error("length() requires array");
        return TY_INT;
      }

      /// max(arr)
      if (auto *M = dynamic_cast<Max *>(E))
      {
        ValueType t = inferExpr(M->getArray());
        if (t != TY_ARRAY)
          error("max() requires array");
        return TY_INT;
      }

      /// index(arr,i)
      if (auto *I = dynamic_cast<Index *>(E))
      {
        ValueType t = inferExpr(I->getArray());
        inferExpr(I->getPosition());
        if (t != TY_ARRAY)
          error("index() requires array");
        return TY_INT;
      }

      return TY_UNKNOWN;
    }

    /// ==========================
    ///        Visit ها
    /// ==========================

    void visit(Program &Node) override
    {
      for (auto *child : Node.getdata())
        if (child)
          child->accept(*this);
    }

    void visit(STMs &N) override
    {
      for (auto *P : N.getStatements())
        if (P)
          P->accept(*this);
    }

    void visit(Declaration &Node) override
    {
      StringRef name = Node.getName();
      if (SymTab.count(name))
      {
        error("Variable redeclared", name);
        return;
      }

      ValueType T = convertType(Node.getVarType());
      SymTab[name] = {T, T == TY_ARRAY};

      /// Initialization
      if (Node.getInitializer())
      {
        ValueType R = inferExpr(Node.getInitializer());

        if (T == TY_BOOL && R != TY_BOOL)
          error("Cannot assign non-bool to bool", name);
        if (T == TY_INT && R == TY_FLOAT)
          error("Cannot assign float to int", name);
      }

      /// Array initializer
      if (!Node.getArrayInitializer().empty())
      {
        if (T != TY_ARRAY)
          error("Non-array variable initialized with array", name);
      }
    }

    void visit(Final &Node) override
    {
      if (Node.getKind() == Final::Ident)
      {
        StringRef name = Node.getVal();
        if (!SymTab.count(name))
          error("Use of undeclared variable", name);
      }

      /// ++ / --
      if (Node.getKind() == Final::PostfixPlusPlus ||
          Node.getKind() == Final::PostfixMinusMinus ||
          Node.getKind() == Final::PrefixPlusPlus ||
          Node.getKind() == Final::PrefixMinusMinus)
      {
        Expr *inner = Node.getArg1();
        if (auto *F = dynamic_cast<Final *>(inner))
        {
          if (F->getKind() == Final::Ident)
          {
            auto it = SymTab.find(F->getVal());
            if (it == SymTab.end())
            {
              error("++/-- used on undeclared variable", F->getVal());
              return;
            }
            if (it->second.type != TY_INT)
              error("++/-- only allowed on int");
          }
        }
      }
    }

    void visit(BinaryOp &Node) override
    {
      inferExpr(&Node);
    }

    void visit(Assignment &Node) override
    {
      Final *L = Node.getLeft();
      if (!L || L->getKind() != Final::Ident)
      {
        error("Assignment LHS must be identifier");
        return;
      }

      StringRef name = L->getVal();
      if (!SymTab.count(name))
      {
        error("Assignment to undeclared variable", name);
        return;
      }

      ValueType LType = SymTab[name].type;

      /// سه حالت مختلف Assignment داریم

      /// حالت: x = expr
      if (Node.getRight())
      {
        ValueType R = inferExpr(Node.getRight());

        if (LType == TY_BOOL && R != TY_BOOL)
          error("Assigning non-bool to bool", name);
        if (LType == TY_INT && R == TY_FLOAT)
          error("Assigning float to int", name);
        return;
      }

      /// حالت binary سه‌ورودی مثل ADD x y z
      if (Node.getRight2() && Node.getRight3())
      {
        inferExpr(Node.getRight2());
        inferExpr(Node.getRight3());
        return;
      }

      /// حالت: INC x / DEC x / PLE / MIE
      if (Node.getRight2() && !Node.getRight3())
      {
        inferExpr(Node.getRight2());
        return;
      }

      /// حالت INC / DEC بدون Operand
      return;
    }

    void visit(Comparison &Node) override
    {
      inferExpr(&Node);
    }

    void visit(LogicalExpr &Node) override
    {
      inferExpr(&Node);
    }

    void visit(IfStmt &Node) override
    {
      inferExpr(Node.getCondition());
      if (Node.getIfBody())
        Node.getIfBody()->accept(*this);
      for (auto *E : Node.getEleseIfs())
        if (E)
          E->accept(*this);
      if (Node.getElse())
        Node.getElse()->accept(*this);
    }

    void visit(ElseIfStmt &Node) override
    {
      inferExpr(Node.getCondition());
      if (Node.getBody())
        Node.getBody()->accept(*this);
    }

    void visit(ElseStmt &Node) override
    {
      if (Node.getBody())
        Node.getBody()->accept(*this);
    }

    void visit(ForStmt &Node) override
    {
      if (Node.getInit())
        Node.getInit()->accept(*this);
      inferExpr(Node.getCondition());
      if (Node.getUpdate())
        Node.getUpdate()->accept(*this);
      if (Node.getBody())
        Node.getBody()->accept(*this);
    }

    void visit(ForeachStmt &Node) override
    {
      StringRef arr = Node.getArray();
      if (!SymTab.count(arr))
        error("Foreach on undeclared array", arr);
      else if (SymTab[arr].type != TY_ARRAY)
        error("Foreach requires array", arr);

      if (Node.getBody())
        Node.getBody()->accept(*this);
    }

    void visit(ArrayIteration &Node) override
    {
      StringRef name = Node.getArrayName();
      if (!SymTab.count(name))
        error("Array iteration on undeclared array", name);
      else if (!SymTab[name].isArray)
        error("Variable is not array", name);

      inferExpr(Node.getIndexExpr());
    }

    void visit(PrintStmt &Node) override
    {
      inferExpr(Node.getValue());
    }

    void visit(RangeComprehension &Node) override
    {
      inferExpr(Node.getGeneratorExpr());
      inferExpr(Node.getArray());
      if (Node.getCondition())
        inferExpr(Node.getCondition());
    }

    void visit(Max &Node) override
    {
      inferExpr(&Node);
    }

    void visit(Index &Node) override
    {
      inferExpr(&Node);
    }

    void visit(Find &Node) override
    {
      inferExpr(Node.getArray());
      inferExpr(Node.getCondition());
    }

    void visit(Length &Node) override
    {
      inferExpr(&Node);
    }

    void visit(MatchStmt &Node) override
    {
      inferExpr(Node.getCondition());
      for (auto *C : Node.getCases())
        if (C)
          C->accept(*this);
    }

    void visit(CaseStmt &Node) override
    {
      if (Node.getBody())
        Node.getBody()->accept(*this);
    }
  };

} // namespace nms

/// ==========================
///       تابع اصلی سمنتیک
/// ==========================
bool Sema::semantic(Program *Tree)
{
  nms::SemaChecker checker;
  Tree->accept(checker);
  return !checker.hasError();
}
