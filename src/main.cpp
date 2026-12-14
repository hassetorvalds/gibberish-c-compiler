#include "lexer/lexer.hpp"

#include <CLI11.hpp>

#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>

int main(int argc, char** argv)
{
    CLI::App app{"GibCC - C subset compiler"};
    std::string path;
    app.add_option("source", path, "C source file")->required()->check(CLI::ExistingFile);
    app.add_flag("--tokens", "Print tokens with line and column numbers (default)");
    CLI11_PARSE(app, argc, argv);

    std::ifstream input(path, std::ios::binary);
    if (!input)
    {
        std::cerr << path << ": cannot open source file\n";
        return 1;
    }

    try
    {
        const std::string source{std::istreambuf_iterator<char>(input), {}};
        Lexer lexer(source);
        std::ostringstream output;
        while (true)
        {
            const Token token = lexer.getNextToken();
            if (token.type == LexerType::END_OF_FILE)
                break;

            output << "Token: " << token.value
                   << ", Type: " << static_cast<int>(token.type)
                   << ", Line: " << token.line
                   << ", Column: " << token.column << '\n';
        }
        std::cout << output.str();
    }
    catch (const std::ios_base::failure& error)
    {
        std::cerr << path << ": cannot read source file: " << error.what() << '\n';
        return 1;
    }
    catch (const std::runtime_error& error)
    {
        std::cerr << path << ": Lexer error: " << error.what() << '\n';
        return 1;
    }
}
