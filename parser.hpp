#pragma once
#include <vector>
#include "lexer.hpp"

void parseTokens(std::vector<LexedToken>& tokens);

/**Extract a datatype from the tokens
 * @param tokens The tokens to parse from
 * @param position The position to parse at, after return, this will point to the next token after the data type
 * @return A datatype parsed from the tokens
 */
std::shared_ptr<DataType> parseDataType(std::vector<LexedToken>& tokens, size_t& position);
