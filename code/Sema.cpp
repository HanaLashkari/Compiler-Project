#include "Sema.h"
#include "AST.h"
#include "llvm/ADT/StringMap.h"
#include "llvm/Support/raw_ostream.h"
#include <string>

using llvm::StringRef;

namespace nms
{

  /// ===========================
  ///    Semantic Internal Types
  /// ===========================
  enum ValueType
  {
    TY_INT,
    TY_FLOAT,
    TY_BOOL,
    TY_ARRAY,
    TY_UNKNOWN
  };

  static ValueType convertDeclType(Declaration::Type T)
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

  static ValueType literalType(Final *F)
  {
    switch (F->getKind())
    {
    case Final::Boolean:
      return TY_BOOL;
    case Final::NumberInt:
      return TY_INT;
    case Final::NumberFloat:
      return TY_FLOAT;
    default:
      return TY_UNKNOWN;
    }
  }

  /// ==============================
  ///      Symbol Table Entry
  /// ==============================
  struct VarInfo
  {
    ValueType type;
    bool isArray;
  };

  /// ==============================
  ///    Context: Condition vs Block
  /// ==============================
  enum ContextKind
  {
    CTX_CONDITION,
    CTX_BLOCK
  };

  /// auto restore context
  struct ContextGuard
  {
    ContextKind &ctx;
    ContextKind old;
    ContextGuard(ContextKind &c, ContextKind newC) : ctx(c), old(c) { ctx = newC; }
    ~ContextGuard() { ctx = old; }
  };

  /// =======================================
  ///           Semantic Checker
  /// =======================================
  class SemaChecker : public ASTVisitor
  {
    llvm::StringMap<VarInfo> SymTab;
    bool HasError = false;

    ContextKind Ctx = CTX_BLOCK; // default: inside code blocks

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

    /// ================
    ///  Expr Type Infer
    /// ================
    ValueType inferExpr(Expr *E)
    {
      if (!E)
        return TY_UNKNOWN;

      /// ----- Final -----
      if (auto *F = dynamic_cast<Final *>(E))
      {
        if (F->getKind() == Final::Ident)
        {
          StringRef name = F->getVal();
          if (!SymTab.count(name))
          {
            error("Use of undeclared variable", name);
            return TY_UNKNOWN;
          }
          return SymTab[name].type;
        }
        return literalType(F);
      }

      /// ----- BinaryOp -----
      if (auto *B = dynamic_cast<BinaryOp *>(E))
      {

        // در بلاک استفادهٔ مستقیم از + - * / % ممنوع
        if (Ctx == CTX_BLOCK)
        {
          switch (B->getOperator())
          {
          case BinaryOp::Plus:
          case BinaryOp::Minus:
          case BinaryOp::Mul:
          case BinaryOp::Div:
          case BinaryOp::Mod:
            error("Arithmetic operators (+,-,*,/,%) are not allowed inside blocks. Use ADD/SUB/MUL/DIV/MOD instead");
            break;
          default:
            break;
          }
        }

        ValueType L = inferExpr(B->getLeft());
        ValueType R = inferExpr(B->getRight());

        /// division/mod by zero
        if (B->getOperator() == BinaryOp::Div || B->getOperator() == BinaryOp::Mod)
        {
          if (auto *Rf = dynamic_cast<Final *>(B->getRight()))
          {
            if (Rf->getKind() == Final::NumberInt && Rf->getVal() == "0")
              error("Division by zero");
            if (Rf->getKind() == Final::NumberFloat &&
                (Rf->getVal() == "0" || Rf->getVal() == "0.0"))
              error("Division by zero");
          }
        }

        /// boolean ops
        if (B->getOperator() == BinaryOp::And || B->getOperator() == BinaryOp::Or)
        {
          if (L != TY_BOOL || R != TY_BOOL)
            error("Logical AND/OR only allowed for bool");
          return TY_BOOL;
        }

        if (L == TY_FLOAT || R == TY_FLOAT)
          return TY_FLOAT;
        return TY_INT;
      }

      /// Comparison
      if (auto *C = dynamic_cast<Comparison *>(E))
      {
        inferExpr(C->getLeft());
        inferExpr(C->getRight());
        return TY_BOOL;
      }

      /// LogicalExpr
      if (auto *L = dynamic_cast<LogicalExpr *>(E))
      {
        inferExpr(L->getLeft());
        inferExpr(L->getRight());
        return TY_BOOL;
      }

      /// to_int / to_float / to_bool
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

      /// abs
      if (auto *A = dynamic_cast<Abs *>(E))
      {
        ValueType t = inferExpr(A->getValue());
        if (t != TY_INT && t != TY_FLOAT)
          error("abs() requires numeric type");
        return t;
      }

      /// length(arr) → int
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

      /// index(arr,pos)
      if (auto *I = dynamic_cast<Index *>(E))
      {
        ValueType t = inferExpr(I->getArray());
        inferExpr(I->getPosition());
        if (t != TY_ARRAY)
          error("index() requires array");
        return TY_INT;
      }

      /// find(arr, cond)
      if (auto *F = dynamic_cast<Find *>(E))
      {
        if (inferExpr(F->getArray()) != TY_ARRAY)
          error("find() requires array");
        inferExpr(F->getCondition());
        return TY_INT;
      }

      return TY_UNKNOWN;
    }

    /// ================
    ///    Visitors
    /// ================

    void visit(Program &Node) override
    {
      for (auto *n : Node.getdata())
        if (n)
          n->accept(*this);
    }

    void visit(STMs &Node) override
    {
      for (auto *s : Node.getStatements())
      {
        ContextGuard g(Ctx, CTX_BLOCK);
        if (s)
          s->accept(*this);
      }
    }

    void visit(Declaration &Node) override
    {
      StringRef name = Node.getName();
      if (SymTab.count(name))
      {
        error("Variable redeclared", name);
        return;
      }
      ValueType T = convertDeclType(Node.getVarType());
      SymTab[name] = {T, T == TY_ARRAY};

      /// initializer
      if (Node.getInitializer())
      {
        ValueType R = inferExpr(Node.getInitializer());
        if (T == TY_BOOL && R != TY_BOOL)
          error("Initializer type mismatch for bool", name);
        if (T == TY_INT && R == TY_FLOAT)
          error("Initializer float → int not allowed", name);
      }

      /// array initializer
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
        if (!SymTab.count(Node.getVal()))
          error("Use of undeclared variable", Node.getVal());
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
          StringRef name = F->getVal();
          if (!SymTab.count(name))
          {
            error("++/-- on undeclared variable", name);
            return;
          }
          if (SymTab[name].type != TY_INT)
            error("++/-- only valid on int", name);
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
        error("Left side of assignment must be identifier");
        return;
      }

      StringRef name = L->getVal();
      if (!SymTab.count(name))
      {
        error("Assignment to undeclared variable", name);
        return;
      }
      ValueType LT = SymTab[name].type;

      /// case: x = right
      if (Node.getRight())
      {
        ValueType RT = inferExpr(Node.getRight());
        if (LT == TY_BOOL && RT != TY_BOOL)
          error("Assigning non-bool to bool", name);
        if (LT == TY_INT && RT == TY_FLOAT)
          error("Assigning float to int", name);
        return;
      }

      /// multi-operand forms (ADD, SUB, etc.)
      if (Node.getRight2())
        inferExpr(Node.getRight2());
      if (Node.getRight3())
        inferExpr(Node.getRight3());
    }

    void visit(Comparison &Node) override { inferExpr(&Node); }
    void visit(LogicalExpr &Node) override { inferExpr(&Node); }

    void visit(IfStmt &Node) override
    {
      {
        ContextGuard g(Ctx, CTX_CONDITION);
        inferExpr(Node.getCondition());
      }
      {
        ContextGuard g(Ctx, CTX_BLOCK);
        if (Node.getIfBody())
          Node.getIfBody()->accept(*this);
      }

      for (auto *E : Node.getEleseIfs())
      {
        {
          ContextGuard g(Ctx, CTX_CONDITION);
          inferExpr(E->getCondition());
        }
        {
          ContextGuard g(Ctx, CTX_BLOCK);
          if (E->getBody())
            E->getBody()->accept(*this);
        }
      }

      if (Node.getElse())
      {
        ContextGuard g(Ctx, CTX_BLOCK);
        Node.getElse()->accept(*this);
      }
    }

    void visit(ElseIfStmt &Node) override
    {
      {
        ContextGuard g(Ctx, CTX_CONDITION);
        inferExpr(Node.getCondition());
      }
      {
        ContextGuard g(Ctx, CTX_BLOCK);
        if (Node.getBody())
          Node.getBody()->accept(*this);
      }
    }

    void visit(ElseStmt &Node) override
    {
      ContextGuard g(Ctx, CTX_BLOCK);
      if (Node.getBody())
        Node.getBody()->accept(*this);
    }

    void visit(ForStmt &Node) override
    {
      if (Node.getInit())
      {
        ContextGuard g(Ctx, CTX_BLOCK);
        Node.getInit()->accept(*this);
      }

      {
        ContextGuard g(Ctx, CTX_CONDITION);
        inferExpr(Node.getCondition());
      }

      {
        ContextGuard g(Ctx, CTX_BLOCK);
        if (Node.getUpdate())
          Node.getUpdate()->accept(*this);
        if (Node.getBody())
          Node.getBody()->accept(*this);
      }
    }

    void visit(ForeachStmt &Node) override
    {
      StringRef arr = Node.getArray();
      if (!SymTab.count(arr))
        error("Foreach on undeclared variable", arr);
      else if (SymTab[arr].type != TY_ARRAY)
        error("Foreach target must be array", arr);

      ContextGuard g(Ctx, CTX_BLOCK);
      if (Node.getBody())
        Node.getBody()->accept(*this);
    }

    void visit(ArrayIteration &Node) override
    {
      StringRef arr = Node.getArrayName();
      if (!SymTab.count(arr))
        error("Array access on undeclared variable", arr);
      else if (!SymTab[arr].isArray)
        error("Variable is not an array", arr);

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

    void visit(Max &Node) override { inferExpr(&Node); }
    void visit(Index &Node) override { inferExpr(&Node); }
    void visit(Find &Node) override
    {
      inferExpr(Node.getArray());
      inferExpr(Node.getCondition());
    }
    void visit(Length &Node) override { inferExpr(&Node); }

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

/// ===============================
///       MAIN SEMA FUNCTION
/// ===============================
bool Sema::semantic(Program *Tree)
{
  if (!Tree)
    return false;
  nms::SemaChecker checker;
  Tree->accept(checker);
  return !checker.hasError();
}
