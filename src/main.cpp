#include<iostream>
#include<fstream>
#include<string>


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

    std::string line;
    while (std::getline(file, line)) {
        std::cout << line << "\n";
    }
    file.close();

    return 0;
}