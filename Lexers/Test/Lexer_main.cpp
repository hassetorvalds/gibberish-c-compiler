#include<Lexers/Lexer_1.hpp>
#include<iostream>
#include<fstream>

int main(int argc, char* argv[]){
    if(argc < 2){
        std::cerr << "Usage: " << argv[0] << " <source_file>" << std::endl;
        return 1;
    }

    std::ifstream sourceFile(argv[1]);
    if(!sourceFile){
        std::cerr << "Error: Could not open file " << argv[1] << std::endl;
        return 1;
    }

    std::string sourceCode((std::istreambuf_iterator<char>(sourceFile)),
                            std::istreambuf_iterator<char>());

    Lexer lexer(sourceCode);
    Token token;

    try{
        while((token = lexer.getNextToken()).type != LexerType::END_OF_FILE){
            std::cout << "Token: " << token.value
                      << ", Type: " << static_cast<int>(token.type)
                      << ", Line: " << token.line
                      << ", Column: " << token.column
                      << std::endl;
        }
    } catch(const std::runtime_error& e){
        std::cerr << "Lexer error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}