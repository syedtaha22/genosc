#include<iostream>
#include<fstream>
#include<string>

#include "genos/lexer/scanner.hpp"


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
    genos::lexer::Scanner scanner(source);

    for (const genos::lexer::Token &tok : scanner.tokenize()) {
        std::cout << tok << "\n";
    }

    file.close();

    return 0;
}