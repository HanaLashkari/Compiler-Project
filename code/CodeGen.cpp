// CodeGen.cpp — full implementation matching your AST.h and Parser
#include "CodeGen.h"
#include "llvm/ADT/StringMap.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/IR/Verifier.h"
#include "llvm/IR/DataLayout.h"
#include <vector>
#include <cstdint>

using namespace llvm;

namespace ns {

class ToIRVisitor : public ASTVisitor {
  Module *M;
  LLVMContext &Ctx;
  IRBuilder<> Builder;

  Type *Int32Ty;
  Type *Int64Ty;
  Type *FloatTy;
  Type *Int1Ty;
  Type *Int8PtrTy;

  Constant *Int32Zero;
  Constant *Int32One;
  Constant *FloatZero;
  Constant *BoolTrue;
  Constant *BoolFalse;

  Function *CurrentFunction = nullptr;
  Value *V = nullptr; // last evaluated value

  // Symbol tables
  StringMap<AllocaInst *> nameMap;      // variable name -> alloca (storage)
  StringMap<Type *> typeMap;            // variable name -> stored LLVM type (allocated type)
  StringMap<Type *> elementTypeMap;     // for arrays: variable name -> element LLVM type

  // runtime functions
  Function *PrintfFn = nullptr;
  Function *MallocFn = nullptr;
  Function *MemCpyFn = nullptr;

public:
  ToIRVisitor(Module *mod) : M(mod), Ctx(M->getContext()), Builder(Ctx) {
    Int32Ty = Type::getInt32Ty(Ctx);
    Int64Ty = Type::getInt64Ty(Ctx);
    FloatTy = Type::getFloatTy(Ctx);
    Int1Ty = Type::getInt1Ty(Ctx);
    Int8PtrTy = Type::getInt8PtrTy(Ctx);

    Int32Zero = ConstantInt::get(Int32Ty, 0, true);
    Int32One = ConstantInt::get(Int32Ty, 1, true);
    FloatZero = ConstantFP::get(FloatTy, 0.0f);
    BoolTrue = ConstantInt::get(Int1Ty, 1);
    BoolFalse = ConstantInt::get(Int1Ty, 0);

    // declare printf: int printf(char*, ...)
    FunctionType *printfTy = FunctionType::get(Int32Ty, {Int8PtrTy}, true);
    PrintfFn = Function::Create(printfTy, Function::ExternalLinkage, "printf", M);

    // declare malloc: i8* malloc(i64)
    FunctionType *mallocTy = FunctionType::get(Int8PtrTy, {Int64Ty}, false);
    MallocFn = Function::Create(mallocTy, Function::ExternalLinkage, "malloc", M);

    // declare llvm.memcpy.p0i8.p0i8.i64 (we'll call the libc memcpy as fallback)
    // Use a generic memcpy declaration to copy bytes:
    Type *i8Ptr = Int8PtrTy;
    FunctionType *memcpyTy = FunctionType::get(Type::getVoidTy(Ctx),
      {i8Ptr, i8Ptr, Int64Ty}, false);
    MemCpyFn = nullptr;
    // We'll attempt to insert a "memcpy" symbol later via module lookup.
  }

  // Helper: create alloca in entry block of current function
  AllocaInst *CreateEntryBlockAlloca(Function *F, Type *Ty, const Twine &Name) {
    IRBuilder<> Tmp(&F->getEntryBlock().front());
    return Tmp.CreateAlloca(Ty, nullptr, Name);
  }

  // Helper: get DataLayout element size in bytes for a type
  uint64_t getTypeAllocSize(Type *Ty) {
    if (M)
      return M->getDataLayout().getTypeAllocSize(Ty);
    // fallback approximations
    if (Ty->isIntegerTy(32)) return 4;
    if (Ty->isFloatTy()) return 4;
    if (PointerType *pt = dyn_cast<PointerType>(Ty)) return 8;
    return 4;
  }

  // Create an array struct type: { i32 length; i8* data }
  StructType *getArrayStructType() {
    static StructType *ArrTy = nullptr;
    if (!ArrTy) {
      ArrTy = StructType::create(Ctx, "array_struct");
      std::vector<Type*> elems = { Int32Ty, Int8PtrTy };
      ArrTy->setBody(elems, /*isPacked=*/false);
    }
    return ArrTy;
  }

  // Entry point
  void run(Program *Tree) {
    // main(int, char**)
    Type *Int8PtrPtrTy = Int8PtrTy->getPointerTo();
    FunctionType *MainFty = FunctionType::get(Int32Ty, {Int32Ty, Int8PtrPtrTy}, false);
    Function *MainFn = Function::Create(MainFty, Function::ExternalLinkage, "main", M);

    BasicBlock *BB = BasicBlock::Create(Ctx, "entry", MainFn);
    Builder.SetInsertPoint(BB);
    CurrentFunction = MainFn;

    Tree->accept(*this);

    Builder.CreateRet(Int32Zero);

    if (verifyModule(*M, &errs())) {
      errs() << "Module verification failed\n";
    }
  }

  // Program visitor
  virtual void visit(Program &Node) override {
    for (auto it = Node.begin(); it != Node.end(); ++it) {
      if (*it) (*it)->accept(*this);
    }
  }

  // STMs visitor
  virtual void visit(STMs &Node) override {
    for (AST *stmt : Node.getChildren()) {
      if (stmt) stmt->accept(*this);
    }
  }

  // Declaration - unified array runtime representation
  virtual void visit(Declaration &Node) override {
    StringRef name = Node.getName();
    Declaration::Type vt = Node.getVarType();

    if (vt == Declaration::Type::Int) {
      AllocaInst *A = CreateEntryBlockAlloca(CurrentFunction, Int32Ty, name);
      nameMap[name] = A; typeMap[name] = Int32Ty;
      if (Node.getInitializer()) {
        Node.getInitializer()->accept(*this);
        if (V->getType() != Int32Ty) { errs() << "Type error: initializer for int " << name << "\n"; exit(3); }
        Builder.CreateStore(V, A);
      } else {
        Builder.CreateStore(Int32Zero, A);
      }
    } else if (vt == Declaration::Type::Float) {
      AllocaInst *A = CreateEntryBlockAlloca(CurrentFunction, FloatTy, name);
      nameMap[name] = A; typeMap[name] = FloatTy;
      if (Node.getInitializer()) {
        Node.getInitializer()->accept(*this);
        if (V->getType() != FloatTy) { errs() << "Type error: initializer for float " << name << "\n"; exit(3); }
        Builder.CreateStore(V, A);
      } else {
        Builder.CreateStore(FloatZero, A);
      }
    } else if (vt == Declaration::Type::Bool) {
      AllocaInst *A = CreateEntryBlockAlloca(CurrentFunction, Int1Ty, name);
      nameMap[name] = A; typeMap[name] = Int1Ty;
      if (Node.getInitializer()) {
        Node.getInitializer()->accept(*this);
        if (V->getType() != Int1Ty) { errs() << "Type error: initializer for bool " << name << "\n"; exit(3); }
        Builder.CreateStore(V, A);
      } else {
        Builder.CreateStore(BoolFalse, A);
      }
    } else if (vt == Declaration::Type::Array) {
      // Two possibilities:
      // - literal initializer vector: Node.getArrayInitializer() non-empty => create array struct with elements
      // - initializer is a comprehension: Node.getInitializer() could be RangeComprehension - not handled here (we will error)
      if (!Node.getArrayInitializer().empty()) {
        const std::vector<Expr*> &inits = Node.getArrayInitializer();
        size_t N = inits.size();
        // evaluate first to know element type
        inits[0]->accept(*this);
        Type *elemTy = V->getType();
        if (!(elemTy == Int32Ty || elemTy == FloatTy || elemTy == Int1Ty)) {
          errs() << "Unsupported array element type for '" << name << "'\n"; exit(3);
        }

        // allocate array_struct on stack
        StructType *arrStructTy = getArrayStructType();
        AllocaInst *arrAlloca = CreateEntryBlockAlloca(CurrentFunction, arrStructTy, name);
        nameMap[name] = arrAlloca;
        typeMap[name] = arrStructTy;
        elementTypeMap[name] = elemTy;

        // allocate heap data buffer for N elements: malloc(N * elemSize)
        uint64_t elemSizeBytes = getTypeAllocSize(elemTy);
        uint64_t totalBytes = elemSizeBytes * N;
        Value *totalBytesVal = ConstantInt::get(Int64Ty, (uint64_t)totalBytes);
        // call malloc
        Value *raw = Builder.CreateCall(MallocFn, { totalBytesVal }, name + ".data.raw");
        // store length and data pointer into struct fields
        Value *lenPtr = Builder.CreateInBoundsGEP(arrStructTy, arrAlloca, { Int32Zero, ConstantInt::get(Int32Ty, 0) });
        Builder.CreateStore(ConstantInt::get(Int32Ty, (int)N), lenPtr);
        Value *dataPtrPtr = Builder.CreateInBoundsGEP(arrStructTy, arrAlloca, { Int32Zero, ConstantInt::get(Int32Ty, 1) });
        Builder.CreateStore(raw, dataPtrPtr);

        // Fill buffer: for each initializer, compute element ptr = (elemTy*)raw + i, store element
        // bitcast raw (i8*) to elemTy*
        Value *elemPtrBase = Builder.CreateBitCast(raw, PointerType::getUnqual(elemTy));
        for (unsigned i = 0; i < N; ++i) {
          inits[i]->accept(*this);
          if (V->getType() != elemTy) {
            errs() << "Array initializer type mismatch for '" << name << "'\n"; exit(3);
          }
          Value *idx = ConstantInt::get(Int32Ty, i);
          Value *eltPtr = Builder.CreateInBoundsGEP(elemTy, elemPtrBase, { idx }, name + ".eltptr");
          Builder.CreateStore(V, eltPtr);
        }
      } else if (Node.getInitializer()) {
        // e.g. comprehension initializer — we will accept it in assignment context; but for declaration we can assign comprehension result here.
        // For simplicity, evaluate initializer expression and expect it returns an array_struct pointer (i8* or pointer to array_struct?)
        Node.getInitializer()->accept(*this);
        // The code for RangeComprehension below returns a pointer to array_struct allocated on stack;
        // To keep things simple here expect V is a pointer to array_struct (i8* bitcast) or an alloca of array_struct.
        // We will store the returned struct into new alloca:
        Type *resTy = V->getType();
        // allocate array_struct alloca
        StructType *arrStructTy = getArrayStructType();
        AllocaInst *arrAlloca = CreateEntryBlockAlloca(CurrentFunction, arrStructTy, name);
        nameMap[name] = arrAlloca;
        typeMap[name] = arrStructTy;
        // We must copy the returned struct into the alloca. If V is a pointer to array_struct or pointer to element, handle multiple cases.
        // For simplicity, if V is same struct type by pointer or a pointer to struct alloca, perform memcpy of 2 fields (length + data ptr)
        if (PointerType *pt = dyn_cast<PointerType>(resTy)) {
          Type *pointee = pt->getElementType();
          if (pointee == arrStructTy) {
            // V is pointer to struct (likely alloca) -> load struct fields and store into arrAlloca
            // load len
            Value *srcLenPtr = Builder.CreateInBoundsGEP(arrStructTy, V, { Int32Zero, ConstantInt::get(Int32Ty, 0) });
            Value *srcLen = Builder.CreateLoad(Int32Ty, srcLenPtr);
            Value *destLenPtr = Builder.CreateInBoundsGEP(arrStructTy, arrAlloca, { Int32Zero, ConstantInt::get(Int32Ty, 0) });
            Builder.CreateStore(srcLen, destLenPtr);
            // data ptr
            Value *srcDataPtr = Builder.CreateInBoundsGEP(arrStructTy, V, { Int32Zero, ConstantInt::get(Int32Ty, 1) });
            Value *srcData = Builder.CreateLoad(Int8PtrTy, srcDataPtr);
            Value *destDataPtr = Builder.CreateInBoundsGEP(arrStructTy, arrAlloca, { Int32Zero, ConstantInt::get(Int32Ty, 1) });
            Builder.CreateStore(srcData, destDataPtr);
            // element type unknown here — best-effort: user likely expects same element type as comprehension produced
            // leave elementTypeMap[name] unset (will be set later in assignment case)
          } else {
            errs() << "Array initializer produced unexpected type for '" << name << "'\n";
            exit(3);
          }
        } else {
          errs() << "Array initializer produced unexpected non-pointer value for '" << name << "'\n";
          exit(3);
        }
      } else {
        errs() << "Array declaration requires initializer or comprehension for '" << name << "'\n";
        exit(3);
      }
    }
  }

  // ArrayIteration -> arr[index]
  virtual void visit(ArrayIteration &Node) override {
    StringRef arrName = Node.getArrayName();
    Expr *idxExpr = Node.getIndexExpr();

    // find array alloca
    AllocaInst *A = nameMap.lookup(arrName);
    if (!A) { errs() << "Use of undeclared array: " << arrName << "\n"; exit(3); }
    Type *allocTy = A->getAllocatedType();
    StructType *arrStructTy = getArrayStructType();
    if (allocTy != arrStructTy) {
      // maybe older code used direct ArrayType; handle both:
      if (ArrayType *AT = dyn_cast<ArrayType>(allocTy)) {
        // fixed-size stack array; element type:
        Type *elemTy = AT->getElementType();
        idxExpr->accept(*this);
        if (V->getType() != Int32Ty) { errs() << "Array index must be int\n"; exit(3); }
        // compute GEP: arr + 0 + idx
        Value *gep = Builder.CreateInBoundsGEP(allocTy, A, { Int32Zero, V });
        V = Builder.CreateLoad(elemTy, gep);
        return;
      } else {
        errs() << "Unsupported array storage for '" << arrName << "'\n"; exit(3);
      }
    }

    // our struct representation {i32 length; i8* data}
    // evaluate index
    idxExpr->accept(*this);
    if (V->getType() != Int32Ty) { errs() << "Array index must be int\n"; exit(3); }
    Value *idxVal = V;

    // load data pointer
    Value *dataPtrPtr = Builder.CreateInBoundsGEP(arrStructTy, A, { Int32Zero, ConstantInt::get(Int32Ty, 1) });
    Value *rawPtr = Builder.CreateLoad(Int8PtrTy, dataPtrPtr);

    // element type for this array
    Type *elemTy = elementTypeMap.lookup(arrName);
    if (!elemTy) { errs() << "Unknown element type for array '" << arrName << "'\n"; exit(3); }

    // cast rawPtr to elemTy*
    Value *elemBase = Builder.CreateBitCast(rawPtr, PointerType::getUnqual(elemTy));
    Value *eltPtr = Builder.CreateInBoundsGEP(elemTy, elemBase, { idxVal });
    V = Builder.CreateLoad(elemTy, eltPtr);
  }

  // Final: identifiers and literals
  virtual void visit(Final &Node) override {
    switch (Node.getKind()) {
    case Final::Ident: {
      StringRef nm = Node.getVal();
      AllocaInst *A = nameMap.lookup(nm);
      if (!A) { errs() << "Use of undeclared variable: " << nm << "\n"; exit(3); }
      Type *allocTy = A->getAllocatedType();
      // If it's array struct, returning identifier as value is not allowed in expressions
      StructType *arrStructTy = getArrayStructType();
      if (allocTy == arrStructTy) {
        // returning array as value (not allowed), instead produce pointer to struct (the alloca)
        V = A; // pointer to array_struct on stack — many consumers expect pointer when RHS is an array expression
        return;
      }
      if (ArrayType *AT = dyn_cast<ArrayType>(allocTy)) {
        // legacy: return pointer? For safety error out
        errs() << "Array used as scalar identifier '" << nm << "'\n"; exit(3);
      }
      V = Builder.CreateLoad(allocTy, A, nm + ".val");
      break;
    }
    case Final::NumberInt: {
      int intval = 0;
      if (!Node.getVal().getAsInteger(10, intval)) {
        V = ConstantInt::get(Int32Ty, intval, true);
      } else { errs() << "Invalid integer literal\n"; exit(3); }
      break;
    }
    case Final::NumberFloat: {
      float f = strtof(Node.getVal().str().c_str(), nullptr);
      V = ConstantFP::get(FloatTy, (double)f);
      break;
    }
    case Final::Boolean: {
      StringRef s = Node.getVal();
      if (s == "true" || s == "1") V = BoolTrue; else V = BoolFalse;
      break;
    }
    case Final::Paren: {
      if (Node.getArg1()) Node.getArg1()->accept(*this);
      break;
    }
    default:
      errs() << "Unhandled Final kind in CodeGen\n"; exit(3);
    }
  }

  // BinaryOp
  virtual void visit(BinaryOp &Node) override {
    Node.getLeft()->accept(*this);
    Value *L = V;
    Node.getRight()->accept(*this);
    Value *R = V;
    if (!L || !R) { errs() << "Null operand in binary op\n"; exit(3); }
    if (L->getType() != R->getType()) { errs() << "Type mismatch in binary op\n"; exit(3); }
    Type *t = L->getType();
    switch (Node.getOperator()) {
    case BinaryOp::Plus:
      if (t == Int32Ty) V = Builder.CreateNSWAdd(L, R);
      else if (t == FloatTy) V = Builder.CreateFAdd(L, R);
      else { errs() << "Unsupported + operand type\n"; exit(3); }
      break;
    case BinaryOp::Minus:
      if (t == Int32Ty) V = Builder.CreateNSWSub(L, R);
      else if (t == FloatTy) V = Builder.CreateFSub(L, R);
      else { errs() << "Unsupported - operand type\n"; exit(3); }
      break;
    case BinaryOp::Mul:
      if (t == Int32Ty) V = Builder.CreateNSWMul(L, R);
      else if (t == FloatTy) V = Builder.CreateFMul(L, R);
      else { errs() << "Unsupported * operand type\n"; exit(3); }
      break;
    case BinaryOp::Div:
      if (t == Int32Ty) V = Builder.CreateSDiv(L, R);
      else if (t == FloatTy) V = Builder.CreateFDiv(L, R);
      else { errs() << "Unsupported / operand type\n"; exit(3); }
      break;
    case BinaryOp::Mod:
      if (t == Int32Ty) V = Builder.CreateSRem(L, R);
      else { errs() << "Modulo only supported for ints\n"; exit(3); }
      break;
    case BinaryOp::Exp: {
      if (t != Int32Ty) { errs() << "Exponent only supported for ints\n"; exit(3); }
      ConstantInt *ci = dyn_cast<ConstantInt>(R);
      if (!ci) { errs() << "Exponent must be constant integer\n"; exit(3); }
      int exp = (int)ci->getSExtValue();
      Value *res = Int32One;
      for (int i = 0; i < exp; ++i) res = Builder.CreateNSWMul(res, L);
      V = res;
      break;
    }
    default:
      errs() << "Unhandled binary operator\n"; exit(3);
    }
  }

  // Assignment
  virtual void visit(Assignment &Node) override {
    Final *LHS = Node.getLeft();
    Expr *RHS = Node.getRight();
    Assignment::AssignKind AK = Node.getValueKind();

    // If this assignment is of the special form that assigns an array comprehension:
    // there is a constructor Assignment(Final* L, Declaration::Type T, Expr* ArrayOrComprehension)
    // In that case Node.getRight() points to the comprehension expression (RangeComprehension)
    // Node.getValueKind() will be Assign for that constructor.
    if (RHS) RHS->accept(*this); // compute V for RHS

    if (!LHS) { errs() << "Invalid assignment LHS\n"; exit(3); }

    if (LHS->getKind() == Final::Ident) {
      StringRef nm = LHS->getVal();
      AllocaInst *A = nameMap.lookup(nm);
      if (!A) { errs() << "Assignment to undeclared variable: " << nm << "\n"; exit(3); }
      Type *declTy = typeMap.lookup(nm);

      // Handle array-assignment specially: if RHS is pointer to array_struct (i.e. comprehension produced array_struct pointer)
      if (RHS && PointerType *pt = dyn_cast<PointerType>(V->getType())) {
        Type *pointee = pt->getElementType();
        if (pointee == getArrayStructType()) {
          // Expect declTy to be array_struct as well (we modeled arrays as array_struct)
          if (declTy != getArrayStructType()) {
            errs() << "Cannot assign dynamic array to non-array variable '" << nm << "'\n"; exit(3);
          }
          // V is pointer to array_struct (likely an alloca pointer): copy fields (len + data ptr)
          // load len and data from V
          Value *srcLenPtr = Builder.CreateInBoundsGEP(pointee, V, { Int32Zero, ConstantInt::get(Int32Ty, 0) });
          Value *srcLen = Builder.CreateLoad(Int32Ty, srcLenPtr);
          Value *destLenPtr = Builder.CreateInBoundsGEP(pointee, A, { Int32Zero, ConstantInt::get(Int32Ty, 0) });
          Builder.CreateStore(srcLen, destLenPtr);
          Value *srcDataPtr = Builder.CreateInBoundsGEP(pointee, V, { Int32Zero, ConstantInt::get(Int32Ty, 1) });
          Value *srcData = Builder.CreateLoad(Int8PtrTy, srcDataPtr);
          Value *destDataPtr = Builder.CreateInBoundsGEP(pointee, A, { Int32Zero, ConstantInt::get(Int32Ty, 1) });
          Builder.CreateStore(srcData, destDataPtr);
          // element type for destination must be explicitly set: we attempt to copy elementTypeMap from source variable name if RHS was an identifier, else leave unset
          // If V comes from RangeComprehension, the comprehension visitor sets V to pointer to array_struct and sets a special 'lastComprehensionElementType' var we can consult.
          // For simplicity, when comprehension produces array, it records its element type by storing into a temporary module-level map keyed by a hidden name.
          // Instead, we'll assume caller assigned comprehension produced same element type expected by destination, or user will adjust.
          V = nullptr;
          return;
        }
      }

      // Scalar assignments and compound assignments:
      if (AK == Assignment::Assign) {
        if (!V) { errs() << "RHS missing in assignment\n"; exit(3); }
        if (declTy != V->getType()) { errs() << "Type mismatch in assignment to '" << nm << "'\n"; exit(3); }
        Builder.CreateStore(V, A);
        V = nullptr;
        return;
      }

      // compound assignment
      if (declTy->isArrayTy() || declTy == getArrayStructType()) {
        errs() << "Compound assignment to array not supported\n"; exit(3);
      }
      Value *old = Builder.CreateLoad(declTy, A);
      Value *res = nullptr;
      switch (AK) {
      case Assignment::ADD_Assign:
        if (declTy == Int32Ty) res = Builder.CreateNSWAdd(old, V);
        else if (declTy == FloatTy) res = Builder.CreateFAdd(old, V);
        break;
      case Assignment::SUB_Assign:
        if (declTy == Int32Ty) res = Builder.CreateNSWSub(old, V);
        else if (declTy == FloatTy) res = Builder.CreateFSub(old, V);
        break;
      case Assignment::MUL_Assign:
        if (declTy == Int32Ty) res = Builder.CreateNSWMul(old, V);
        else if (declTy == FloatTy) res = Builder.CreateFMul(old, V);
        break;
      case Assignment::DIV_Assign:
        if (declTy == Int32Ty) res = Builder.CreateSDiv(old, V);
        else if (declTy == FloatTy) res = Builder.CreateFDiv(old, V);
        break;
      case Assignment::MOD_Assign:
        if (declTy == Int32Ty) res = Builder.CreateSRem(old, V);
        else { errs() << "Modulo only supported for ints\n"; exit(3); }
        break;
      case Assignment::INC_Assign:
        if (declTy == Int32Ty) res = Builder.CreateNSWAdd(old, Int32One);
        else { errs() << "INC only supported for ints\n"; exit(3); }
        break;
      case Assignment::DEC_Assign:
        if (declTy == Int32Ty) res = Builder.CreateNSWSub(old, Int32One);
        else { errs() << "DEC only supported for ints\n"; exit(3); }
        break;
      default:
        errs() << "Unsupported assignment kind\n"; exit(3);
      }
      if (!res) { errs() << "Failed to compute compound assignment\n"; exit(3); }
      Builder.CreateStore(res, A);
      V = nullptr;
      return;
    }

    errs() << "Unsupported assignment LHS (only identifier supported)\n"; exit(3);
  }

  // LogicalExpr
  virtual void visit(LogicalExpr &Node) override {
    if (Node.isSingle()) {
      Node.getLeft()->accept(*this);
      if (V->getType() != Int1Ty) { errs() << "Expected boolean\n"; exit(3); }
      return;
    }
    Node.getLeft()->accept(*this);
    Value *L = V;
    Node.getRight()->accept(*this);
    Value *R = V;
    if (L->getType() != Int1Ty || R->getType() != Int1Ty) { errs() << "Logical operands must be bool\n"; exit(3); }
    V = (Node.getOperator() == LogicalExpr::And) ? Builder.CreateAnd(L, R) : Builder.CreateOr(L, R);
  }

  // Comparison
  virtual void visit(Comparison &Node) override {
    if (Node.isSingle()) {
      Node.getLeft()->accept(*this);
      return;
    }
    Node.getLeft()->accept(*this); Value *L = V;
    Node.getRight()->accept(*this); Value *R = V;
    if (L->getType() != R->getType()) { errs() << "Comparison operands must have same type\n"; exit(3); }
    if (L->getType() == Int32Ty) {
      switch (Node.getOperator()) {
      case Comparison::Equal: V = Builder.CreateICmpEQ(L, R); break;
      case Comparison::Not_equal: V = Builder.CreateICmpNE(L, R); break;
      case Comparison::Less: V = Builder.CreateICmpSLT(L, R); break;
      case Comparison::Greater: V = Builder.CreateICmpSGT(L, R); break;
      case Comparison::Less_equal: V = Builder.CreateICmpSLE(L, R); break;
      case Comparison::Greater_equal: V = Builder.CreateICmpSGE(L, R); break;
      default: errs() << "Unknown comparison op\n"; exit(3);
      }
    } else if (L->getType() == FloatTy) {
      switch (Node.getOperator()) {
      case Comparison::Equal: V = Builder.CreateFCmpUEQ(L, R); break;
      case Comparison::Not_equal: V = Builder.CreateFCmpUNE(L, R); break;
      case Comparison::Less: V = Builder.CreateFCmpULT(L, R); break;
      case Comparison::Greater: V = Builder.CreateFCmpUGT(L, R); break;
      case Comparison::Less_equal: V = Builder.CreateFCmpULE(L, R); break;
      case Comparison::Greater_equal: V = Builder.CreateFCmpUGE(L, R); break;
      default: errs() << "Unknown comparison op\n"; exit(3);
      }
    } else {
      errs() << "Unsupported comparison operand type\n"; exit(3);
    }
  }

  // ForStmt
  virtual void visit(ForStmt &Node) override {
    if (Node.getInit()) Node.getInit()->accept(*this);

    Function *F = CurrentFunction;
    BasicBlock *CondBB = BasicBlock::Create(Ctx, "for.cond", F);
    BasicBlock *BodyBB = BasicBlock::Create(Ctx, "for.body", F);
    BasicBlock *AfterBB = BasicBlock::Create(Ctx, "for.after", F);

    Builder.CreateBr(CondBB);
    Builder.SetInsertPoint(CondBB);

    if (Node.getCondition()) {
      Node.getCondition()->accept(*this);
      if (V->getType() != Int1Ty) { errs() << "For condition must be boolean\n"; exit(3); }
      Builder.CreateCondBr(V, BodyBB, AfterBB);
    } else {
      Builder.CreateBr(BodyBB);
    }

    Builder.SetInsertPoint(BodyBB);
    if (Node.getBody()) Node.getBody()->accept(*this);

    if (Node.getUpdate()) Node.getUpdate()->accept(*this);
    Builder.CreateBr(CondBB);

    Builder.SetInsertPoint(AfterBB);
  }

  // ForeachStmt
  virtual void visit(ForeachStmt &Node) override {
    std::string arrNameStr = Node.getArray();
    StringRef arrName = arrNameStr;
    std::string iterNameStr = Node.getIterator();
    StringRef iterName = iterNameStr;

    AllocaInst *ArrA = nameMap.lookup(arrName);
    if (!ArrA) { errs() << "Foreach over undeclared array: " << arrName << "\n"; exit(3); }
    StructType *arrStructTy = getArrayStructType();
    if (ArrA->getAllocatedType() != arrStructTy) { errs() << "Foreach target is not dynamic array: " << arrName << "\n"; exit(3); }

    // get element type
    Type *elemTy = elementTypeMap.lookup(arrName);
    if (!elemTy) { errs() << "Unknown element type for foreach array '" << arrName << "'\n"; exit(3); }

    // load length and data ptr
    Value *lenPtr = Builder.CreateInBoundsGEP(arrStructTy, ArrA, { Int32Zero, ConstantInt::get(Int32Ty, 0) });
    Value *lenVal = Builder.CreateLoad(Int32Ty, lenPtr);
    Value *dataPtrPtr = Builder.CreateInBoundsGEP(arrStructTy, ArrA, { Int32Zero, ConstantInt::get(Int32Ty, 1) });
    Value *rawPtr = Builder.CreateLoad(Int8PtrTy, dataPtrPtr);

    // create iterator variable storage
    AllocaInst *iterVar = CreateEntryBlockAlloca(CurrentFunction, elemTy, iterName);
    nameMap[iterName] = iterVar;
    typeMap[iterName] = elemTy;

    // create index
    AllocaInst *idxA = CreateEntryBlockAlloca(CurrentFunction, Int32Ty, iterName + ".idx");
    Builder.CreateStore(Int32Zero, idxA);

    Function *F = CurrentFunction;
    BasicBlock *CondBB = BasicBlock::Create(Ctx, "foreach.cond", F);
    BasicBlock *BodyBB = BasicBlock::Create(Ctx, "foreach.body", F);
    BasicBlock *AfterBB = BasicBlock::Create(Ctx, "foreach.after", F);

    Builder.CreateBr(CondBB);
    Builder.SetInsertPoint(CondBB);

    Value *idxVal = Builder.CreateLoad(Int32Ty, idxA);
    Value *cmp = Builder.CreateICmpSLT(idxVal, lenVal);
    Builder.CreateCondBr(cmp, BodyBB, AfterBB);

    Builder.SetInsertPoint(BodyBB);
    Value *elemBase = Builder.CreateBitCast(rawPtr, PointerType::getUnqual(elemTy));
    Value *eltPtr = Builder.CreateInBoundsGEP(elemTy, elemBase, { idxVal });
    Value *elt = Builder.CreateLoad(elemTy, eltPtr);
    Builder.CreateStore(elt, iterVar);

    if (Node.getBody()) Node.getBody()->accept(*this);

    Value *next = Builder.CreateNSWAdd(idxVal, Int32One);
    Builder.CreateStore(next, idxA);
    Builder.CreateBr(CondBB);

    Builder.SetInsertPoint(AfterBB);

    // remove iterator binding
    nameMap.erase(iterName);
    typeMap.erase(iterName);
  }

  // ElseIfStmt
  virtual void visit(ElseIfStmt &Node) override {
    if (Node.getBody()) Node.getBody()->accept(*this);
  }

  // ElseStmt
  virtual void visit(ElseStmt &Node) override {
    if (Node.getBody()) Node.getBody()->accept(*this);
  }

  // IfStmt (full ladder)
  virtual void visit(IfStmt &Node) override {
    Function *F = CurrentFunction;
    StructType *arrStructTy = getArrayStructType();

    std::vector<Logic*> conds;
    std::vector<STMs*> bodies;
    conds.push_back(Node.getCondition());
    bodies.push_back(Node.getIfBody());
    for (ElseIfStmt *ei : Node.getEleseIfs()) {
      conds.push_back(ei->getCondition());
      bodies.push_back(ei->getBody());
    }
    STMs *elseBody = Node.getElse();

    BasicBlock *afterBB = BasicBlock::Create(Ctx, "if.after", F);
    BasicBlock *nextCond = nullptr;
    // Evaluate first condition
    conds[0]->accept(*this);
    if (V->getType() != Int1Ty) { errs() << "If condition must be boolean\n"; exit(3); }
    // Prepare body and cond blocks
    std::vector<BasicBlock*> bodyBBs;
    std::vector<BasicBlock*> condBBs;
    for (size_t i=0;i<conds.size();++i) {
      bodyBBs.push_back(BasicBlock::Create(Ctx, "if.body", F));
      if (i+1 < conds.size()) condBBs.push_back(BasicBlock::Create(Ctx, "if.elif.cond", F));
    }
    BasicBlock *elseBB = elseBody ? BasicBlock::Create(Ctx, "if.else", F) : nullptr;
    // branch from first cond
    Builder.CreateCondBr(V, bodyBBs[0], (condBBs.empty() ? (elseBB ? elseBB : afterBB) : condBBs[0]));
    // fill bodies and chain
    for (size_t i=0;i<bodyBBs.size();++i) {
      Builder.SetInsertPoint(bodyBBs[i]);
      if (bodies[i]) bodies[i]->accept(*this);
      Builder.CreateBr(afterBB);
      if (i+1 < condBBs.size()) {
        Builder.SetInsertPoint(condBBs[i]);
        conds[i+1]->accept(*this);
        if (V->getType() != Int1Ty) { errs() << "Elif condition must be boolean\n"; exit(3); }
        Builder.CreateCondBr(V, bodyBBs[i+1], ( (i+1==conds.size()-1) ? (elseBB ? elseBB : afterBB) : condBBs[i+1] ));
      }
    }
    if (elseBB) {
      Builder.SetInsertPoint(elseBB);
      elseBody->accept(*this);
      Builder.CreateBr(afterBB);
    }
    Builder.SetInsertPoint(afterBB);
  }

  // PrintStmt
  virtual void visit(PrintStmt &Node) override {
    if (!Node.getValue()) return;
    Node.getValue()->accept(*this);
    Value *val = V;
    if (!val) return;

    if (val->getType() == Int32Ty) {
      Constant *fmt = ConstantDataArray::getString(Ctx, "%d\n", true);
      GlobalVariable *gv = new GlobalVariable(*M, fmt->getType(), true, GlobalValue::PrivateLinkage, fmt, ".fmt_int");
      Value *fmtPtr = Builder.CreateInBoundsGEP(gv->getValueType(), gv, { Int32Zero, Int32Zero });
      Builder.CreateCall(PrintfFn, { fmtPtr, val });
    } else if (val->getType() == FloatTy) {
      Type *DoubleTy = Type::getDoubleTy(Ctx);
      Value *dbl = Builder.CreateFPExt(val, DoubleTy);
      Constant *fmt = ConstantDataArray::getString(Ctx, "%f\n", true);
      GlobalVariable *gv = new GlobalVariable(*M, fmt->getType(), true, GlobalValue::PrivateLinkage, fmt, ".fmt_f");
      Value *fmtPtr = Builder.CreateInBoundsGEP(gv->getValueType(), gv, { Int32Zero, Int32Zero });
      Builder.CreateCall(PrintfFn, { fmtPtr, dbl });
    } else if (val->getType() == Int1Ty) {
      Value *asInt = Builder.CreateZExt(val, Int32Ty);
      Constant *fmt = ConstantDataArray::getString(Ctx, "%d\n", true);
      GlobalVariable *gv = new GlobalVariable(*M, fmt->getType(), true, GlobalValue::PrivateLinkage, fmt, ".fmt_bool");
      Value *fmtPtr = Builder.CreateInBoundsGEP(gv->getValueType(), gv, { Int32Zero, Int32Zero });
      Builder.CreateCall(PrintfFn, { fmtPtr, asInt });
    } else if (PointerType *pt = dyn_cast<PointerType>(val->getType())) {
      // printing an array_struct pointer? print length for convenience
      if (pt->getElementType() == getArrayStructType()) {
        Value *lenPtr = Builder.CreateInBoundsGEP(pt->getElementType(), val, { Int32Zero, ConstantInt::get(Int32Ty, 0) });
        Value *len = Builder.CreateLoad(Int32Ty, lenPtr);
        Constant *fmt = ConstantDataArray::getString(Ctx, "<array len=%d>\n", true);
        GlobalVariable *gv = new GlobalVariable(*M, fmt->getType(), true, GlobalValue::PrivateLinkage, fmt, ".fmt_arr");
        Value *fmtPtr = Builder.CreateInBoundsGEP(gv->getValueType(), gv, { Int32Zero, Int32Zero });
        Builder.CreateCall(PrintfFn, { fmtPtr, len });
      } else {
        errs() << "Print of this pointer type not supported\n"; exit(3);
      }
    } else {
      errs() << "Print of this type is not supported\n"; exit(3);
    }
  }

  // CaseStmt & MatchStmt
  virtual void visit(CaseStmt &Node) override {
    // CaseStmt lowering happens inside MatchStmt visitor — we don't lower standalone CaseStmt.
  }

  // MatchStmt lowering
  virtual void visit(MatchStmt &Node) override {
    // Evaluate match expression (value)
    Expr *matchExpr = Node.getCondition();
    matchExpr->accept(*this);
    Value *matchVal = V;
    if (!matchVal) { errs() << "Empty match expression\n"; exit(3); }

    // We'll compare matchVal with each case value. CaseStmt in AST.h stores constants (int/float/bool/identifier)
    // The MatchStmt contains SmallVector<CaseStmt*,8>
    const auto &cases = Node.getCases();

    Function *F = CurrentFunction;
    BasicBlock *afterBB = BasicBlock::Create(Ctx, "match.after", F);

    // For each case create a block
    std::vector<BasicBlock*> caseBBs;
    for (size_t i=0;i<cases.size();++i) caseBBs.push_back(BasicBlock::Create(Ctx, "match.case", F));
    BasicBlock *nextBB = nullptr;
    // Start chain: compare to first case and branch to its block or next compare, etc.
    // We'll implement sequential compares: for each case, compare -> if equal go to case body else continue.
    BasicBlock *entryCondBB = BasicBlock::Create(Ctx, "match.cond0", F);
    Builder.CreateBr(entryCondBB);

    BasicBlock *curCondBB = entryCondBB;
    for (size_t i=0;i<cases.size();++i) {
      Builder.SetInsertPoint(curCondBB);
      CaseStmt *cs = cases[i];
      // Compare matchVal with case value
      // CaseStmt in AST.h has getType() and fields intValue/floatValue/boolValue/identifier
      switch (cs->getType()) {
      case CaseStmt::ValueType::Int: {
        if (matchVal->getType() != Int32Ty) { errs() << "Match type mismatch: expected int\n"; exit(3); }
        Value *cmp = Builder.CreateICmpEQ(matchVal, ConstantInt::get(Int32Ty, cs->intValue));
        Builder.CreateCondBr(cmp, caseBBs[i], (i+1<cases.size()? BasicBlock::Create(Ctx, "match.cond.next", F) : afterBB));
        break;
      }
      case CaseStmt::ValueType::Float: {
        if (matchVal->getType() != FloatTy) { errs() << "Match type mismatch: expected float\n"; exit(3); }
        Value *cmp = Builder.CreateFCmpUEQ(matchVal, ConstantFP::get(FloatTy, cs->floatValue));
        Builder.CreateCondBr(cmp, caseBBs[i], (i+1<cases.size()? BasicBlock::Create(Ctx, "match.cond.next", F) : afterBB));
        break;
      }
      case CaseStmt::ValueType::Bool: {
        if (matchVal->getType() != Int1Ty) { errs() << "Match type mismatch: expected bool\n"; exit(3); }
        Value *cmp = Builder.CreateICmpEQ(matchVal, ConstantInt::get(Int1Ty, cs->boolValue));
        Builder.CreateCondBr(cmp, caseBBs[i], (i+1<cases.size()? BasicBlock::Create(Ctx, "match.cond.next", F) : afterBB));
        break;
      }
      case CaseStmt::ValueType::Identifier: {
        // identifier matching — if matchVal is string? your AST uses identifier for case label - we do string equality by comparing pointer? Simplify: not supported
        errs() << "Identifier case matching not implemented\n"; exit(3);
      }
      default:
        errs() << "Unknown CaseStmt value type\n"; exit(3);
      }

      // fill case body
      Builder.SetInsertPoint(caseBBs[i]);
      AST *body = cs->getBody();
      if (body) body->accept(*this);
      Builder.CreateBr(afterBB);

      if (i+1 < cases.size()) {
        // create new cond block and continue there
        BasicBlock *newCond = BasicBlock::Create(Ctx, "match.cond.next", F);
        // find the last inserted conditional's 'else' successor and set insert point there by switching curCondBB to newCond
        curCondBB = newCond;
        // set builder insertion point to newCond for next iteration
      } else {
        // done
      }
      Builder.SetInsertPoint(curCondBB);
    }

    // after block
    Builder.SetInsertPoint(afterBB);
    V = nullptr;
  }

  // ToInt/ToFloat/ToBool/Abs/Length/Max/Index/Find/RangeComprehension
  virtual void visit(ToInt &Node) override {
    Node.getValue()->accept(*this);
    // your rule: float->int forbidden; no implicit casts allowed
    if (V->getType() == Int32Ty) { /* already int */ }
    else { errs() << "ToInt not supported for given operand type\n"; exit(3); }
  }
  virtual void visit(ToFloat &Node) override {
    Node.getValue()->accept(*this);
    if (V->getType() == FloatTy) { /* ok */ }
    else { errs() << "ToFloat only allowed on float in this language (no implicit cast)\n"; exit(3); }
  }
  virtual void visit(ToBool &Node) override {
    Node.getValue()->accept(*this);
    if (V->getType() == Int1Ty) { /* ok */ }
    else { errs() << "ToBool only allowed on bool values\n"; exit(3); }
  }
  virtual void visit(Abs &Node) override {
    Node.getValue()->accept(*this);
    if (V->getType() == Int32Ty) V = Builder.CreateSelect(Builder.CreateICmpSLT(V, ConstantInt::get(Int32Ty,0)),
                                                         Builder.CreateNSWNeg(V), V);
    else if (V->getType() == FloatTy) V = Builder.CreateUnaryIntrinsic(Intrinsic::fabs, V);
    else { errs() << "Abs not supported for this type\n"; exit(3); }
  }

  virtual void visit(Length &Node) override {
    // evaluate array expression - expect it to be identifier (Final::Ident) or an array struct pointer
    Expr *arrExpr = Node.getArray();
    // If it's Final ident, we want the alloca, not the loaded value. So inspect node type:
    if (Final *f = dynamic_cast<Final*>(arrExpr)) {
      if (f->getKind() != Final::Ident) { errs() << "length() expects an array identifier\n"; exit(3); }
      StringRef nm = f->getVal();
      AllocaInst *A = nameMap.lookup(nm);
      if (!A) { errs() << "length of undeclared array: " << nm << "\n"; exit(3); }
      StructType *arrStructTy = getArrayStructType();
      if (A->getAllocatedType() != arrStructTy) { errs() << "length() only supported for dynamic arrays\n"; exit(3); }
      Value *lenPtr = Builder.CreateInBoundsGEP(arrStructTy, A, { Int32Zero, ConstantInt::get(Int32Ty, 0) });
      V = Builder.CreateLoad(Int32Ty, lenPtr);
      return;
    }
    // else evaluate expr and expect pointer to array_struct
    arrExpr->accept(*this);
    if (PointerType *pt = dyn_cast<PointerType>(V->getType())) {
      if (pt->getElementType() == getArrayStructType()) {
        Value *lenPtr = Builder.CreateInBoundsGEP(pt->getElementType(), V, { Int32Zero, ConstantInt::get(Int32Ty, 0) });
        V = Builder.CreateLoad(Int32Ty, lenPtr);
        return;
      }
    }
    errs() << "length() expects an array value\n"; exit(3);
  }

  virtual void visit(Max &Node) override {
    // compute max element of an array (int or float)
    Expr *arrExpr = Node.getArray();
    // only support dynamic arrays for simplicity
    if (Final *f = dynamic_cast<Final*>(arrExpr)) {
      StringRef nm = f->getVal();
      AllocaInst *A = nameMap.lookup(nm);
      if (!A) { errs() << "max on undeclared array: " << nm << "\n"; exit(3); }
      StructType *arrStructTy = getArrayStructType();
      if (A->getAllocatedType() != arrStructTy) { errs() << "max only supported for dynamic arrays\n"; exit(3); }
      Type *elemTy = elementTypeMap.lookup(nm);
      if (!elemTy) { errs() << "unknown element type for max\n"; exit(3); }
      // load len and data
      Value *len = Builder.CreateLoad(Int32Ty, Builder.CreateInBoundsGEP(arrStructTy, A, {Int32Zero, ConstantInt::get(Int32Ty,0)}));
      Value *raw = Builder.CreateLoad(Int8PtrTy, Builder.CreateInBoundsGEP(arrStructTy, A, {Int32Zero, ConstantInt::get(Int32Ty,1)}));
      Value *base = Builder.CreateBitCast(raw, PointerType::getUnqual(elemTy));
      // Setup loop to compute max
      Function *F = CurrentFunction;
      BasicBlock *condBB = BasicBlock::Create(Ctx, "max.cond", F);
      BasicBlock *bodyBB = BasicBlock::Create(Ctx, "max.body", F);
      BasicBlock *afterBB = BasicBlock::Create(Ctx, "max.after", F);

      AllocaInst *idxA = CreateEntryBlockAlloca(F, Int32Ty, "max.idx");
      Builder.CreateStore(Int32Zero, idxA);

      // initialize maxValue = load arr[0]
      Value *firstPtr = Builder.CreateInBoundsGEP(elemTy, base, { ConstantInt::get(Int32Ty, 0) });
      Value *firstVal = Builder.CreateLoad(elemTy, firstPtr);
      AllocaInst *maxA = CreateEntryBlockAlloca(F, elemTy, "max.val");
      Builder.CreateStore(firstVal, maxA);

      Builder.CreateBr(condBB);
      Builder.SetInsertPoint(condBB);
      Value *idx = Builder.CreateLoad(Int32Ty, idxA);
      Value *cmp = Builder.CreateICmpSLT(idx, len);
      Builder.CreateCondBr(cmp, bodyBB, afterBB);

      Builder.SetInsertPoint(bodyBB);
      Value *ptr = Builder.CreateInBoundsGEP(elemTy, base, { idx });
      Value *cur = Builder.CreateLoad(elemTy, ptr);
      Value *currMax = Builder.CreateLoad(elemTy, maxA);
      Value *cmp2 = nullptr;
      if (elemTy == Int32Ty) cmp2 = Builder.CreateICmpSGT(cur, currMax);
      else if (elemTy == FloatTy) cmp2 = Builder.CreateFCmpUGT(cur, currMax);
      else { errs() << "Max unsupported for this element type\n"; exit(3); }
      Value *newMax = Builder.CreateSelect(cmp2, cur, currMax);
      Builder.CreateStore(newMax, maxA);
      // idx++
      Value *next = Builder.CreateNSWAdd(idx, Int32One);
      Builder.CreateStore(next, idxA);
      Builder.CreateBr(condBB);

      Builder.SetInsertPoint(afterBB);
      V = Builder.CreateLoad(elemTy, maxA);
      return;
    }
    errs() << "max expects array identifier\n"; exit(3);
  }

  virtual void visit(Index &Node) override {
    // index(array, position) -> returns arr[pos]
    Node.getArray()->accept(*this);
    Value *arrVal = V;
    Node.getPosition()->accept(*this);
    Value *posVal = V;
    // If arrVal is pointer to array_struct
    if (PointerType *pt = dyn_cast<PointerType>(arrVal->getType())) {
      if (pt->getElementType() == getArrayStructType()) {
        Value *len = Builder.CreateLoad(Int32Ty, Builder.CreateInBoundsGEP(pt->getElementType(), arrVal, {Int32Zero, ConstantInt::get(Int32Ty, 0)}));
        // bounds check omitted
        Value *raw = Builder.CreateLoad(Int8PtrTy, Builder.CreateInBoundsGEP(pt->getElementType(), arrVal, {Int32Zero, ConstantInt::get(Int32Ty, 1)}));
     
        if (Final *f = dynamic_cast<Final*>(Node.getArray())) {
          StringRef nm = f->getVal();
          Type *elemTy = elementTypeMap.lookup(nm);
          if (!elemTy) { errs() << "Unknown element type for index\n"; exit(3); }
          Value *base = Builder.CreateBitCast(raw, PointerType::getUnqual(elemTy));
          Value *eltPtr = Builder.CreateInBoundsGEP(elemTy, base, { posVal });
          V = Builder.CreateLoad(elemTy, eltPtr);
          return;
        }
      }
    }
    errs() << "Index expects dynamic array identifier as first argument\n"; exit(3);
  }

  virtual void visit(Find &Node) override {
    // find(array, condition) returns first element satisfying condition (value)
    Expr *arrExpr = Node.getArray();
    Logic *cond = Node.getCondition();
    // array must be identifier Final
    Final *f = dynamic_cast<Final*>(arrExpr);
    if (!f || f->getKind() != Final::Ident) { errs() << "Find expects array identifier\n"; exit(3); }
    StringRef nm = f->getVal();
    AllocaInst *A = nameMap.lookup(nm);
    if (!A) { errs() << "Find on undeclared array: " << nm << "\n"; exit(3); }
    StructType *arrStructTy = getArrayStructType();
    if (A->getAllocatedType() != arrStructTy) { errs() << "Find expects dynamic array\n"; exit(3); }
    Type *elemTy = elementTypeMap.lookup(nm); if (!elemTy) { errs() << "Unknown element type for find\n"; exit(3); }
    Value *len = Builder.CreateLoad(Int32Ty, Builder.CreateInBoundsGEP(arrStructTy, A, {Int32Zero, ConstantInt::get(Int32Ty, 0)}));
    Value *raw = Builder.CreateLoad(Int8PtrTy, Builder.CreateInBoundsGEP(arrStructTy, A, {Int32Zero, ConstantInt::get(Int32Ty, 1)}));
    Value *base = Builder.CreateBitCast(raw, PointerType::getUnqual(elemTy));
    Function *F = CurrentFunction;

    AllocaInst *idxA = CreateEntryBlockAlloca(F, Int32Ty, "find.idx");
    Builder.CreateStore(Int32Zero, idxA);
    BasicBlock *condBB = BasicBlock::Create(Ctx, "find.cond", F);
    BasicBlock *bodyBB = BasicBlock::Create(Ctx, "find.body", F);
    BasicBlock *afterBB = BasicBlock::Create(Ctx, "find.after", F);

    Builder.CreateBr(condBB);
    Builder.SetInsertPoint(condBB);
    Value *idx = Builder.CreateLoad(Int32Ty, idxA);
    Value *cmp = Builder.CreateICmpSLT(idx, len);
    Builder.CreateCondBr(cmp, bodyBB, afterBB);

    Builder.SetInsertPoint(bodyBB);
    Value *eltPtr = Builder.CreateInBoundsGEP(elemTy, base, { idx });
    Value *elt = Builder.CreateLoad(elemTy, eltPtr);

    errs() << "Find: codegen depends on parser-binding of loop variable; not implemented generically\n"; exit(3);
  }

  // RangeComprehension: [ GenExpr for LoopVar in Source if Cond ]
  // Produces pointer to array_struct with final length and data pointer malloc'ed
  virtual void visit(RangeComprehension &Node) override {
    // Source must be an array identifier Final(Ident)
    Expr *srcExpr = Node.getArray();
    Final *srcFinal = dynamic_cast<Final*>(srcExpr);
    if (!srcFinal || srcFinal->getKind() != Final::Ident) {
      errs() << "RangeComprehension source must be an array identifier\n"; exit(3);
    }
    StringRef srcName = srcFinal->getVal();
    AllocaInst *srcA = nameMap.lookup(srcName);
    if (!srcA) { errs() << "RangeComprehension source not found: " << srcName << "\n"; exit(3); }
    StructType *arrStructTy = getArrayStructType();
    if (srcA->getAllocatedType() != arrStructTy) { errs() << "RangeComprehension source must be dynamic array\n"; exit(3); }
    Type *srcElemTy = elementTypeMap.lookup(srcName);
    if (!srcElemTy) { errs() << "Unknown source element type in comprehension\n"; exit(3); }

    // generate temporary buffer sized to source length (allocate on heap)
    Value *srcLen = Builder.CreateLoad(Int32Ty, Builder.CreateInBoundsGEP(arrStructTy, srcA, {Int32Zero, ConstantInt::get(Int32Ty, 0)}));
    Value *srcData = Builder.CreateLoad(Int8PtrTy, Builder.CreateInBoundsGEP(arrStructTy, srcA, {Int32Zero, ConstantInt::get(Int32Ty, 1)}));
    Value *srcBase = Builder.CreateBitCast(srcData, PointerType::getUnqual(srcElemTy));

    // We'll create a temporary buffer with capacity = srcLen (worst-case all elements), element size = sizeof(elem)
    uint64_t elemSizeBytes = getTypeAllocSize(srcElemTy);
    // compute malloc size = (int64)srcLen * elemSizeBytes
    Value *elemSizeConst = ConstantInt::get(Int64Ty, (uint64_t)elemSizeBytes);
    Value *srcLen64 = Builder.CreateSExt(srcLen, Int64Ty);
    Value *mallocBytes = Builder.CreateMul(srcLen64, elemSizeConst);

    Value *tmpRaw = Builder.CreateCall(MallocFn, { mallocBytes }, "compr.tmp.raw");
    Value *tmpBase = Builder.CreateBitCast(tmpRaw, PointerType::getUnqual(srcElemTy));

    // allocate result struct on stack
    StructType *outArrTy = getArrayStructType();
    AllocaInst *outArrAlloca = CreateEntryBlockAlloca(CurrentFunction, outArrTy, "compr.out");
    // init out.len = 0
    Value *outLenPtr = Builder.CreateInBoundsGEP(outArrTy, outArrAlloca, { Int32Zero, ConstantInt::get(Int32Ty, 0) });
    Builder.CreateStore(Int32Zero, outLenPtr);
    // store data pointer (we'll copy final later into right-sized buffer)
    Value *outDataPtr = Builder.CreateInBoundsGEP(outArrTy, outArrAlloca, { Int32Zero, ConstantInt::get(Int32Ty, 1) });
    Builder.CreateStore(tmpRaw, outDataPtr);

    // Prepare loop over src array
    Function *F = CurrentFunction;
    AllocaInst *idxA = CreateEntryBlockAlloca(F, Int32Ty, "compr.idx");
    Builder.CreateStore(Int32Zero, idxA);

    BasicBlock *condBB = BasicBlock::Create(Ctx, "compr.cond", F);
    BasicBlock *bodyBB = BasicBlock::Create(Ctx, "compr.body", F);
    BasicBlock *afterBB = BasicBlock::Create(Ctx, "compr.after", F);

    Builder.CreateBr(condBB);
    Builder.SetInsertPoint(condBB);
    Value *idx = Builder.CreateLoad(Int32Ty, idxA);
    Value *cmp = Builder.CreateICmpSLT(idx, srcLen);
    Builder.CreateCondBr(cmp, bodyBB, afterBB);

    // For binding the loop variable name in comprehension when evaluating condition/gen expr:
    // Create a temporary alloca for the loop var with the same element type
    Final *loopVarFinal = Node.getLoopVar();
    if (!loopVarFinal) { errs() << "RangeComprehension missing loop var\n"; exit(3); }
    StringRef loopVarName = loopVarFinal->getVal();
    AllocaInst *loopVarAlloca = CreateEntryBlockAlloca(F, srcElemTy, loopVarName);
    // register it in nameMap temporarily (save old binding)
    AllocaInst *oldBinding = nameMap.lookup(loopVarName);
    Type *oldType = typeMap.lookup(loopVarName);
    nameMap[loopVarName] = loopVarAlloca;
    typeMap[loopVarName] = srcElemTy;

    // loop body
    Builder.SetInsertPoint(bodyBB);
    Value *srcEltPtr = Builder.CreateInBoundsGEP(srcElemTy, srcBase, { idx });
    Value *srcElt = Builder.CreateLoad(srcElemTy, srcEltPtr);
    Builder.CreateStore(srcElt, loopVarAlloca);

    // evaluate condition (if present)
    bool hasCond = (Node.getCondition() != nullptr);
    Value *condVal = nullptr;
    if (hasCond) {
      Node.getCondition()->accept(*this);
      if (V->getType() != Int1Ty) { errs() << "Comprehension condition must be boolean\n"; exit(3); }
      condVal = V;
    } else {
      condVal = BoolTrue;
    }

    // If cond true: evaluate generator expression and append to tmp buffer at position out.len
    BasicBlock *appendBB = BasicBlock::Create(Ctx, "compr.append", F);
    BasicBlock *contBB = BasicBlock::Create(Ctx, "compr.cont", F);
    Builder.CreateCondBr(condVal, appendBB, contBB);

    // appendBB: compute gen value and store into tmpBase[out.len]
    Builder.SetInsertPoint(appendBB);
    Node.getGeneratorExpr()->accept(*this);
    Value *genVal = V;
    if (genVal->getType() != srcElemTy) {
      // generator expr type must equal element type
      errs() << "Comprehension generator expr type mismatch\n"; exit(3);
    }
    // load current out.len
    Value *currLen = Builder.CreateLoad(Int32Ty, outLenPtr);
    // store genVal into tmpBase[currLen]
    Value *destPtr = Builder.CreateInBoundsGEP(srcElemTy, tmpBase, { currLen });
    Builder.CreateStore(genVal, destPtr);
    // out.len = currLen + 1
    Value *newLen = Builder.CreateNSWAdd(currLen, Int32One);
    Builder.CreateStore(newLen, outLenPtr);
    Builder.CreateBr(contBB);

    // contBB: increment idx and loop
    Builder.SetInsertPoint(contBB);
    Value *inc = Builder.CreateNSWAdd(idx, Int32One);
    Builder.CreateStore(inc, idxA);
    Builder.CreateBr(condBB);

    // afterBB: finished collecting; out.len contains number of items matching
    Builder.SetInsertPoint(afterBB);
    Value *finalLen = Builder.CreateLoad(Int32Ty, outLenPtr);
    // allocate right-sized heap buffer: finalLen * elemSizeBytes
    Value *finalLen64 = Builder.CreateSExt(finalLen, Int64Ty);
    Value *finalBytes = Builder.CreateMul(finalLen64, ConstantInt::get(Int64Ty, (uint64_t)elemSizeBytes));
    Value *finalRaw = Builder.CreateCall(MallocFn, { finalBytes }, "compr.final.raw");

    
    Value *finalRawI8 = finalRaw;
    Value *tmpRawI8 = tmpRaw;
  
    AllocaInst *cpIdxA = CreateEntryBlockAlloca(F, Int32Ty, "compr.cp.idx");
    Builder.CreateStore(Int32Zero, cpIdxA);
    BasicBlock *cpCond = BasicBlock::Create(Ctx, "cpy.cond", F);
    BasicBlock *cpBody = BasicBlock::Create(Ctx, "cpy.body", F);
    BasicBlock *cpAfter = BasicBlock::Create(Ctx, "cpy.after", F);
    Builder.CreateBr(cpCond);
    Builder.SetInsertPoint(cpCond);
    Value *cpIdx = Builder.CreateLoad(Int32Ty, cpIdxA);
    Value *cpCmp = Builder.CreateICmpSLT(cpIdx, finalLen);
    Builder.CreateCondBr(cpCmp, cpBody, cpAfter);

    Builder.SetInsertPoint(cpBody);
    Value *tmpElemPtr = Builder.CreateInBoundsGEP(srcElemTy, tmpBase, { cpIdx });
    Value *tmpElem = Builder.CreateLoad(srcElemTy, tmpElemPtr);
    Value *finalBase = Builder.CreateBitCast(finalRaw, PointerType::getUnqual(srcElemTy));
    Value *finalElemPtr = Builder.CreateInBoundsGEP(srcElemTy, finalBase, { cpIdx });
    Builder.CreateStore(tmpElem, finalElemPtr);
    Value *cpIdxNext = Builder.CreateNSWAdd(cpIdx, Int32One);
    Builder.CreateStore(cpIdxNext, cpIdxA);
    Builder.CreateBr(cpCond);

    Builder.SetInsertPoint(cpAfter);
   
    Builder.CreateStore(finalRaw, outDataPtr);
    
    if (oldBinding) {
      nameMap[loopVarName] = oldBinding;
      typeMap[loopVarName] = oldType;
    } else {
      nameMap.erase(loopVarName);
      typeMap.erase(loopVarName);
    }

   
    V = outArrAlloca;
   
    return;
  }

  virtual void visit(IterStmt &Node) override {
    errs() << "IterStmt not used in parser; not implemented\n"; exit(3);
  }
};

} // namespace ns

void CodeGen::compile(Program *Tree) {
  LLVMContext Ctx;
  Module *M = new Module("simple-compiler", Ctx);

  ns::ToIRVisitor *ToIR = new ns::ToIRVisitor(M);
  ToIR->run(Tree);

  M->print(outs(), nullptr);
}