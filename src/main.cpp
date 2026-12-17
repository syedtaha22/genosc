#include<iostream>
#include<fstream>
#include<string>

#include "genos/lexer/scanner.hpp"
#include "genos/parser/parser.hpp"
#include "genos/sema/sema.hpp"


// program to read take a .gmd file and print lines

int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <file.gmd>\n";
        return 2;
    }

    std::string path = argv[1];
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << path << "\n";
        return 2;
    }

    std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();

    genos::lexer::Scanner scanner(source);
    std::vector<genos::lexer::Token> tokens = scanner.tokenize();

    genos::parser::Parser parser(tokens);
    genos::parser::Deck deck = parser.parse();

    genos::sema::Analyzer analyzer(deck);
    std::vector<genos::Diagnostic> findings = analyzer.analyze();

    for (const genos::parser::SyntaxError &err : deck.errors) {
        std::cerr << path << ":" << err.line << ": error: " << err.message << "\n";
    }
    
    for (const genos::Diagnostic &d : findings) {
        const char *level = d.severity == genos::Severity::ERROR ? "error" : "warning";
        std::cerr << path << ":" << d.line << ": " << level << ": " << d.message << "\n";
    }

    genos::parser::print_ast(std::cout, deck);
    return (deck.errors.empty() && findings.empty()) ? 0 : 1;
}