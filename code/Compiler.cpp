// #include "CodeGen.h"
#include "Parser.h"
// #include "Sema.h"
#include "Lexer.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/InitLLVM.h"
#include "llvm/Support/raw_ostream.h"

// Define a command-line option for specifying the input expression.
static llvm::cl::opt<std::string>
    Input(llvm::cl::Positional,
          llvm::cl::desc("<input expression>"),
          llvm::cl::init(""));

// The main function of the program.
int main(int argc, const char **argv)
{


    llvm::InitLLVM X(argc, argv);
    llvm::cl::ParseCommandLineOptions(argc, argv, "Parser Debug\n");

    // Initialize Lexer
    Lexer Lex(Input);

    // Optional: Print all tokens from Lexer for sanity check
    llvm::outs() << "=== Lexer Output ===\n";
    Token Tok;
    while (true) {
        Lex.next(Tok);
        llvm::outs() << "TokenKind = " << Tok.getName()
                    << " , Text = \"" << Tok.getText() << "\"\n";
        if (Tok.getKind() == Token::eoi)
            break;
    }
    llvm::outs() << "===================\n\n";

    // Initialize Parser
    Parser P(Lex);

    // Debug flag
    bool debug = true;

    // Parse input
    llvm::outs() << "=== Parsing ===\n";
    Program* Tree = P.parse();

if (!Tree) {
    llvm::errs() << "Parsing failed!\n";
    return 1;
}

// Optional: Print AST or debug info from parser
if (debug) {
    llvm::outs() << "Parsing completed successfully.\n";
}

    //lexer debug
    // Token Tok;           
    // while (true)
    // {
    //     Lex.next(Tok);

    //     llvm::outs() << "TokenKind = " << Tok.getName()
    //                  << " , Text = \"" << Tok.getText() << "\"\n";

    //     if (Tok.getKind() == Token::eoi)
    //         break;
    // }












    // // Initialize the LLVM framework.
    // llvm::InitLLVM X(argc, argv);

    // // Parse command-line options.
    // llvm::cl::ParseCommandLineOptions(argc, argv, "Simple Compiler\n");

    // // Create a lexer object and initialize it with the input expression.
    // Lexer Lex(Input);

    // // Create a parser object and initialize it with the lexer.
    // Parser Parser(Lex);

    // // Parse the input expression and generate an abstract syntax tree (AST).
    // Program *Tree = Parser.parse();

    // // Check if parsing was successful or if there were any syntax errors.
    // if (!Tree || Parser.hasError())
    // {
    //     llvm::errs() << "Syntax errors occurred\n";
    //     return 1;
    // }

    // // Perform semantic analysis on the AST.
    // Sema Semantic;
    // if (Semantic.semantic(Tree))
    // {
    //     llvm::errs() << "Semantic errors occurred\n";
    //     return 1;
    // }

    // // Generate code for the AST using a code generator.
    // CodeGen CodeGenerator;
    // CodeGenerator.compile(Tree);

    // The program executed successfully.
    return 0;
}
