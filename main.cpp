#include <iostream>
#include "lexer.hpp"
#include <vector>

#include "parser.hpp"

int main(int argc, char* argv[]) {
    std::vector<std::string> args(argv, argv + argc);
    if (args.size() < 2) {
        std::cerr << "Usage: " << args[0] << " <source file>" << std::endl;
        return EXIT_FAILURE;
    }
    //TODO processing compile flags and things using argparse

    std::vector<LexedToken> lexedTokens;
    try {
        lexFile(args[1], lexedTokens);
    } catch (std::exception& e) {
        std::cout.flush();
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    std::cout << "Generated " << lexedTokens.size() << " tokens" << std::endl;
    for (auto &lexedToken : lexedTokens) {
        std::cout << lexedToken << " ";
    }
    std::cout << std::endl;

    try {
        //TODO return type
        parseTokens(lexedTokens);
    } catch (std::exception& e) {
        std::cout.flush();
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
