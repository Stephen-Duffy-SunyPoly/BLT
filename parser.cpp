#include "parser.hpp"
#include <stack>
#include <sstream>


void valudatNotEndOfStreamFunction(std::vector<LexedToken> &tokens, size_t i) {
    if (i >= tokens.size()) {
        throw std::runtime_error("Syntax error: reached end of token stream while parsing function: "+tokens[i-1].getLocation().toString());
    }
}

static std::string groupParing(const TokenType token) {
    switch (token) {
        case LESS_THAN_OPERATOR_T:
            return ">";
        case OPEN_BRACE_T:
            return "}";
        case OPEN_PAREN_T:
            return ")";
        case OPEN_SQUARE_BRACKET_T:
            return "]";
        default:
            return "";
    }
}

void parseTokens(std::vector<LexedToken> &tokens) {

    //high level parsing flow:

    //first pass: quickly look through all the tokens and remember function signatures
    std::vector<FunctionSignature> functionSignatures;
    std::stack<TokenType> groupingStack;
    for (size_t i=0;i<tokens.size();i++) {
        if (groupingStack.empty()) {
            //look for the start if a function
            if (tokens[i].type == FUNCTION_KEYWORD_T) {
                i++;
                valudatNotEndOfStreamFunction(tokens, i);
                //we found it. consume the < after it, parse the data type, consume the following >
                if (tokens[i].type != LESS_THAN_OPERATOR_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected < after 'function' but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                i++;
                valudatNotEndOfStreamFunction(tokens, i);
                std::shared_ptr<DataType> returnType = parseDataType(tokens, i);
                valudatNotEndOfStreamFunction(tokens, i);
                if (tokens[i].type != GREATER_THAN_OPERATOR_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected > after data type but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                i++;
                valudatNotEndOfStreamFunction(tokens, i);
                //grab the name identifier
                if (tokens[i].type != IDENTIFIER_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected identifier after function type but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                std::string functionName = tokens[i].value;
                i++;
                valudatNotEndOfStreamFunction(tokens, i);

                if (tokens[i].type != OPEN_PAREN_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected ( after function name but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                //consume the open peren
                i++;
                valudatNotEndOfStreamFunction(tokens, i);
                std::vector<std::shared_ptr<DataType>> parameterTypes;
                while (tokens[i].type != CLOSE_PAREN_T) {
                    //parse data type if not at the end
                    parameterTypes.push_back(parseDataType(tokens, i));
                    //consume the identifier
                    valudatNotEndOfStreamFunction(tokens, i);
                    if (tokens[i].type != IDENTIFIER_T) {
                        std::stringstream ss;
                        ss << tokens[i];
                        throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                    }
                    i++;
                    valudatNotEndOfStreamFunction(tokens, i);
                    //if the nex thing is a cama, repeat
                    if (tokens[i].type == COMMA_T) {
                        i++;
                        valudatNotEndOfStreamFunction(tokens, i);
                    } else if (tokens[i].type != CLOSE_PAREN_T) {
                        std::stringstream ss;
                        ss << tokens[i];
                        throw std::runtime_error("Syntax error: expected , after identifier but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                    }
                    //if the next thing is a close paren, consume it,
                }
                functionSignatures.emplace_back(returnType, functionName, parameterTypes);
                //consume the next brace, and push it to the stack, move i, continue
                i++;
                valudatNotEndOfStreamFunction(tokens, i);
                if (tokens[i].type != OPEN_BRACE_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected { after function signature but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                groupingStack.push(OPEN_BRACE_T);
            }
        } else {
            switch (tokens[i].type) {
                case OPEN_BRACE_T:
                    groupingStack.push(OPEN_BRACE_T);
                    break;
                case CLOSE_BRACE_T:
                    if (groupingStack.top() != OPEN_BRACE_T) {
                        throw std::runtime_error("Syntax error: encountered invalid group closing at: "+tokens[i].getLocation().toString()+" expected: "+groupParing(groupingStack.top()));
                    }
                    groupingStack.pop();
                    break;
                case OPEN_PAREN_T:
                    groupingStack.push(OPEN_PAREN_T);
                    break;
                case CLOSE_PAREN_T:
                    if (groupingStack.top() != OPEN_PAREN_T) {
                        throw std::runtime_error("Syntax error: encountered invalid group closing at: "+tokens[i].getLocation().toString()+" expected: "+groupParing(groupingStack.top()));
                    }
                    groupingStack.pop();
                    break;
                case OPEN_SQUARE_BRACKET_T:
                    groupingStack.push(OPEN_SQUARE_BRACKET_T);
                    break;
                case CLOSE_SQUARE_BRACKET_T:
                    if (groupingStack.top() != OPEN_SQUARE_BRACKET_T) {
                        throw std::runtime_error("Syntax error: encountered invalid group closing at: "+tokens[i].getLocation().toString()+" expected: "+groupParing(groupingStack.top()));
                    }
                    groupingStack.pop();
                    break;
                default: break;
            }
        }
    }
    //we now have all function signatures, check that all the groupings got closed:
    if (!groupingStack.empty()) {
        throw std::runtime_error("Syntax error: reached end of token stream while un closed grouping symbols remained");
    }

    std::cout << "parsed the following function definitions: "<<std::endl;
    for (auto& func: functionSignatures) {
        std::cout << func << std::endl;
    }
    //second pass
    //go section by section
    //at the top level only can parse global vars and function
    //just look for those
}

std::shared_ptr<DataType> parseDataType(std::vector<LexedToken> &tokens, size_t &position) {
    switch (tokens[position].type) {
        case INT_DATATYPE_T:
            position++;
            return std::make_shared<IntType>();
        case FIXED_DATATYPE_T:
            position++;
            return std::make_shared<FixedType>();
        case VOID_DATATYPE_T:
            position++;
            return std::make_shared<VoidType>();
        case POINTER_DATATYPE_T: {
            position++;
            if (position >= tokens.size()) {
                throw std::runtime_error("Syntax error: reached end of token stream while parsing datatype: "+tokens[position-1].getLocation().toString());
            }
            if (tokens[position].type != LESS_THAN_OPERATOR_T) {
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax error: expected < after ptr but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
            position++;
            if (position >= tokens.size()) {
                throw std::runtime_error("Syntax error: reached end of token stream while parsing datatype: "+tokens[position-1].getLocation().toString());
            }
            std::shared_ptr<DataType> referencedType = parseDataType(tokens, position);
            if (position >= tokens.size()) {
                throw std::runtime_error("Syntax error: reached end of token stream while parsing datatype: "+tokens[position-1].getLocation().toString());
            }
            if (tokens[position].type != GREATER_THAN_OPERATOR_T) {
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax error: expected > after ptr ref type but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
            position++;
            return std::make_shared<PointerType>(referencedType);
        }
        default: {
            std::stringstream ss;
            ss << tokens[position];
            throw std::runtime_error("Syntax error: expected data type but got "+ss.str()+" at: "+tokens[position].getLocation().toString());
        }
    }
}
