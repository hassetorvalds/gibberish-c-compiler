#include "lexer/lexer.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using nlohmann::json;

int main(int argc, char** argv)
{
    if (argc != 2)
        return 1;

    std::ifstream input(argv[1]);
    const auto cases = json::parse(input);
    if (!cases.is_array() || cases.empty())
        return 1;

    for (const auto& test : cases)
    {
        Lexer lexer(test.at("source").get<std::string>());
        json actual = json::array();
        try
        {
            Token token;
            do
            {
                token = lexer.getNextToken();
                actual.push_back({static_cast<int>(token.type), token.value, token.line, token.column});
            } while (token.type != LexerType::END_OF_FILE);
        }
        catch (const std::runtime_error& error)
        {
            actual = error.what();
        }

        if (actual != test.at("expected"))
        {
            std::cerr << "Source: " << test.at("source")
                      << "\nExpected: " << test.at("expected")
                      << "\nGot: " << actual << '\n';
            return 1;
        }
    }
}
