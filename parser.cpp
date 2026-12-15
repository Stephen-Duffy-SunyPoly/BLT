#include "parser.hpp"
#include <stack>
#include <sstream>
#include <algorithm>
#include "ast_base.hpp"
#include "ast_nodes.hpp"


struct GlobalVariableData {
    std::string name;
    std::shared_ptr<DataType> type;
    bool immediate;
    std::shared_ptr<AstValueAssignmentStatement> statement;
};

static std::vector<GlobalVariableData> globalVariables;

static void validatNotEndOfStreamFunction(const std::vector<LexedToken> &tokens, const size_t i) {
    if (i >= tokens.size()) {
        throw std::runtime_error("Syntax error: reached end of token stream while parsing function: "+tokens[i-1].getLocation().toString());
    }
}

static void validateNotEndOfStreamGeneral(const std::vector<LexedToken> &tokens, const size_t i, const std::string& currentAction) {
    if (i >= tokens.size()) {
        throw std::runtime_error("Syntax error: reached end of token stream while parsing "+currentAction+": "+tokens[i-1].getLocation().toString());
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

static std::shared_ptr<AstFunctionDefinitionBlock> parseFunction(std::vector<LexedToken> &tokens, size_t &position, const std::shared_ptr<DataType> &returnType, const std::vector<std::
                                                                 shared_ptr<DataType>> &
                                                                 parameterTypes, std::vector<std::string> &parameterNames, const TokenLocationInfo &functionLocation, const std::string
                                                                 &functionName, bool isInline);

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
                validatNotEndOfStreamFunction(tokens, i);
                //we found it. consume the < after it, parse the data type, consume the following >
                if (tokens[i].type != LESS_THAN_OPERATOR_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected < after 'function' but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                i++;
                validatNotEndOfStreamFunction(tokens, i);
                std::shared_ptr<DataType> returnType = parseDataType(tokens, i);
                validatNotEndOfStreamFunction(tokens, i);
                if (tokens[i].type != GREATER_THAN_OPERATOR_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected > after data type but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                i++;
                validatNotEndOfStreamFunction(tokens, i);
                //grab the name identifier
                if (tokens[i].type != IDENTIFIER_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected identifier after function type but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                std::string functionName = tokens[i].value;
                i++;
                validatNotEndOfStreamFunction(tokens, i);

                if (tokens[i].type != OPEN_PAREN_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected ( after function name but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                //consume the open peren
                i++;
                validatNotEndOfStreamFunction(tokens, i);
                std::vector<std::shared_ptr<DataType>> parameterTypes;
                while (tokens[i].type != CLOSE_PAREN_T) {
                    //parse data type if not at the end
                    parameterTypes.push_back(parseDataType(tokens, i));
                    //consume the identifier
                    validatNotEndOfStreamFunction(tokens, i);
                    if (tokens[i].type != IDENTIFIER_T) {
                        std::stringstream ss;
                        ss << tokens[i];
                        throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                    }
                    i++;
                    validatNotEndOfStreamFunction(tokens, i);
                    //if the nex thing is a cama, repeat
                    if (tokens[i].type == COMMA_T) {
                        i++;
                        validatNotEndOfStreamFunction(tokens, i);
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
                validatNotEndOfStreamFunction(tokens, i);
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

    // std::cout << "parsed the following function definitions: "<<std::endl;
    // for (auto& func: functionSignatures) {
    //     std::cout << func << std::endl;
    // }



    //second pass
    //go section by section
    //at the top level only can parse global vars and function
    //just look for those
    //the only valid tokens that can appear at this top level are: immediate, top data type, inline and function
    for (size_t i = 0; i<tokens.size(); i++) {
        //if we wanted to be more efficient, these could be combined into 1 as they will only every be used separately
        bool variableIsImmediate = false;
        bool functionIsInline = false;
        switch (tokens[i].type) {
            case IMMEDIATE_KEYWORD_T:
                variableIsImmediate = true;
                i++;
                validateNotEndOfStreamGeneral(tokens, i,"global variable");
            case INT_DATATYPE_T:
            case FIXED_DATATYPE_T:
            case POINTER_DATATYPE_T:
                //NOTE: VOID is not a valid data type here
            {//TODO parsing string immediates
                //parse variable declaration here
                TokenLocationInfo statementLocation = tokens[i].getLocation();
                std::shared_ptr<DataType> variableType = parseDataType(tokens,i);
                if (variableType->getTypeId()==VOID_TYPE_VALUE) {
                    throw std::runtime_error("Syntax error: void type variables are not allowed. at: "+tokens[i].getLocation().toString());
                }
                validateNotEndOfStreamGeneral(tokens, i,"global variable");
                if (tokens[i].type != IDENTIFIER_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                std::string variableName = tokens[i].value;
                //check to see if this a variable with this name has already been declared
                for (auto &var: globalVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[i].getLocation().toString());
                    }
                }
                i++;
                validateNotEndOfStreamGeneral(tokens, i,"global variable");
                if (tokens[i].type != ASSIGNMENT_OPERATOR_T) {
                    if (tokens[i].type == SEMICOLON_T) {//declaration with no assignment
                        if (variableIsImmediate) {
                            throw std::logic_error("Immediates must be initialized at declaration. at: "+tokens[i].getLocation().toString());
                        }
                        //variable that is declared but not initialized
                        globalVariables.emplace_back(variableName, variableType, variableIsImmediate,nullptr);
                        break;
                    }
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected = after variable name but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                i++;
                validateNotEndOfStreamGeneral(tokens, i,"global variable");
                std::vector endToken = {SEMICOLON_T};
                std::shared_ptr<AstExpression> expression = parseExpression(tokens, i, endToken,{});
                //TODO rewrite to account for the compile time vs assemble time immediate
                globalVariables.emplace_back(variableName, variableType, variableIsImmediate,
                    std::make_shared<AstValueAssignmentStatement>(statementLocation,expression,variableType,variableName,variableIsImmediate)
                );
                // std::cout << astToString(globalVariables.back().statement.get()) << std::endl;
                break;
            }
            case INLINE_KEYWORD_T:
                functionIsInline = true;
                i++;
                validateNotEndOfStreamGeneral(tokens, i,"function");
                if (tokens[i].type != FUNCTION_KEYWORD_T) {
                    throw std::runtime_error("SyntaxError: a function declaration must follow the use of inline. at: "+tokens[i].getLocation().toString());
                }
            case FUNCTION_KEYWORD_T: {
                i++;
                validateNotEndOfStreamGeneral(tokens, i,"function");
                if (tokens[i].type != LESS_THAN_OPERATOR_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected < after 'function' but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                i++;
                validatNotEndOfStreamFunction(tokens, i);
                std::shared_ptr<DataType> returnType = parseDataType(tokens, i);
                validatNotEndOfStreamFunction(tokens, i);
                if (tokens[i].type != GREATER_THAN_OPERATOR_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected > after data type but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                i++;
                validateNotEndOfStreamGeneral(tokens, i,"function");
                if (tokens[i].type != IDENTIFIER_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected identifier after function return type but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                std::string functionName = tokens[i].value;
                TokenLocationInfo functionLocation = tokens[i].getLocation();
                i++;
                validateNotEndOfStreamGeneral(tokens, i,"function");
                if (tokens[i].type != OPEN_PAREN_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected ( after function name but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                //consume the open peren
                i++;
                validatNotEndOfStreamFunction(tokens, i);
                std::vector<std::shared_ptr<DataType>> parameterTypes;
                std::vector<std::string> parameterNames;
                while (tokens[i].type != CLOSE_PAREN_T) {
                    //parse data type if not at the end
                    parameterTypes.push_back(parseDataType(tokens, i));
                    //consume the identifier
                    validatNotEndOfStreamFunction(tokens, i);
                    if (tokens[i].type != IDENTIFIER_T) {
                        std::stringstream ss;
                        ss << tokens[i];
                        throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                    }
                    parameterNames.push_back(tokens[i].value);
                    i++;
                    validatNotEndOfStreamFunction(tokens, i);
                    //if the nex thing is a cama, repeat
                    if (tokens[i].type == COMMA_T) {
                        i++;
                        validatNotEndOfStreamFunction(tokens, i);
                    } else if (tokens[i].type != CLOSE_PAREN_T) {
                        std::stringstream ss;
                        ss << tokens[i];
                        throw std::runtime_error("Syntax error: expected , after identifier but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                    }
                    //if the next thing is a close paren, consume it,
                    i++;
                    validatNotEndOfStreamFunction(tokens, i);
                }
                i++;
                validatNotEndOfStreamFunction(tokens, i);
                if (tokens[i].type != OPEN_BRACE_T) {
                    std::stringstream ss;
                    ss << tokens[i];
                    throw std::runtime_error("Syntax error: expected { after function signature but got: "+ss.str()+" at: "+tokens[i].getLocation().toString());
                }
                i++;
                validatNotEndOfStreamFunction(tokens, i);
                //TODO make sure this exact function signature was not already implemented
                std::shared_ptr<AstNode> functionAst = parseFunction(tokens, i, returnType, parameterTypes, parameterNames,functionLocation,functionName,functionIsInline);
                std::cout << "parsed function: "<< functionName << " " << astToString(functionAst.get()) << std::endl;
                break;
            }
            default: {
                std::stringstream ss;
                ss << tokens[i];
                throw std::runtime_error("Syntax error: encountered unexpected token "+ss.str()+ " at: "+tokens[i].getLocation().toString());
            }
        }
    }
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
            throw std::runtime_error("Syntax error: expected data type but got "+ss.str()+" at: "+tokens[position].getLocation().toString());//=========================================================================================================================
        }
    }
}
//implementation of a Recursive Descent Parser

//precedence 8
static std::shared_ptr<AstExpression> parseExpressionPrimary(std::vector<LexedToken> &tokens, size_t &position, const std::vector<LocalVariableData>& localVariables) {

    validateNotEndOfStreamGeneral(tokens, position, "expression");
    const LexedToken& token = tokens[position];
    switch (tokens[position].type) {
        case NUMBER_T:
            position++;
            if (token.value.starts_with("0x")) {
                return std::make_shared<AstNumberLiteral>(token.getLocation(),std::make_shared<IntType>(),std::stoi(token.value,nullptr,16));
            }
            if (token.value.starts_with("0b")) {
                return std::make_shared<AstNumberLiteral>(token.getLocation(),std::make_shared<IntType>(),std::stoi(token.value,nullptr,2));
            }
            return std::make_shared<AstNumberLiteral>(token.getLocation(),std::make_shared<IntType>(),std::stoi(token.value));
        case FIXED_POINT_NUMBER_T:
            position++;
            return std::make_shared<AstNumberLiteral>(token.getLocation(),std::make_shared<FixedType>(),std::stof(token.value));
        case IDENTIFIER_T: {
            //both variables and function calls have to be determined here
            position++;
            validateNotEndOfStreamGeneral(tokens, position, "expression");
            //to check if this is a function call, check if the next token is an open paren
            if (tokens[position].type == OPEN_PAREN_T) {
                //TODO
                //function
            } else {
                std::string varName = token.value;
                //find this variable
                for (auto & globalVariable : globalVariables) {
                    //first check the globals
                    if (globalVariable.name == varName) {
                        //found it!
                        if (globalVariable.immediate) {
                            //check if it is a compile time vs assemble time immediate
                            std::shared_ptr<AstExpression> expression = std::static_pointer_cast<AstExpression>(globalVariable.statement->getNodes()[0]);
                            if (expression->isCompileTimeValue()) {
                                //if it has a value, we need to check its type
                                if (expression->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
                                    return std::make_shared<AstVariable>(token.getLocation(),globalVariable.type,varName, *std::static_pointer_cast<float>(expression->getValue()));
                                } else {
                                    return std::make_shared<AstVariable>(token.getLocation(),globalVariable.type,varName, *std::static_pointer_cast<int>(expression->getValue()));
                                }
                            } else {
                                return std::make_shared<AstVariable>(token.getLocation(),globalVariable.type,varName, true);
                            }
                        } else {
                            return std::make_shared<AstVariable>(token.getLocation(),globalVariable.type,varName, false);
                        }
                    }
                }
                //if we reach here, check the local variables
                for (auto & localVariable : localVariables) {
                    if (localVariable.name == varName) {
                        return std::make_shared<AstVariable>(token.getLocation(),localVariable.type,varName, false);
                    }
                }
                throw std::runtime_error("Syntax error: invalid identifier at: "+tokens[position].getLocation().toString());
            }
            break;
        }
        case OPEN_PAREN_T: {
            position++;
            validateNotEndOfStreamGeneral(tokens, position, "expression");
            std::vector expEndToken = {CLOSE_PAREN_T};
            std::shared_ptr<AstExpression> subExpression = parseExpression(tokens, position, expEndToken, localVariables);
            position++;
            return subExpression;
        }
        default: {
            std::stringstream ss;
            ss << tokens[position];
            throw std::runtime_error("Syntax error: expected identifier but got "+ss.str()+" at: "+tokens[position].getLocation().toString());
        }

    }
    throw std::runtime_error("PARSE ERROR, THIS SHOULD BE UNREACHABLE");
}

//precedence 7
static std::shared_ptr<AstExpression> parseExpressionUnary(std::vector<LexedToken> &tokens, size_t &position, const std::vector<LocalVariableData> &localVariables) {
    validateNotEndOfStreamGeneral(tokens, position, "expression");
    //unary is different, first check for an operand, then parse the next section
    //<- ~ (type) @ !
    const LexedToken token = tokens[position];
    switch (tokens[position].type) {
        case POINTER_VALUE_OPERATOR_T: {//dereference
            position++;
            std::shared_ptr<AstExpression> rightExpression = parseExpressionUnary(tokens, position, localVariables);
            //ensure the right item is a pointer
            if (!rightExpression->getExpressionType()->isPointer()) {
                throw std::runtime_error("Syntax Error: dereference operator must have a pointer type to the right if it. at: "+token.getLocation().toString());
            }
            return std::make_shared<AstPointerDerefExpression>(token.getLocation(),rightExpression);
        }
        case NEGATE_OPERATOR_T:
            position++;
            return std::make_shared<AstNegateExpression>(token.getLocation(),parseExpressionUnary(tokens, position, localVariables));
        case ADDRESS_OF_OPERATOR_T: {
            position++;
            validateNotEndOfStreamGeneral(tokens, position, "expression");
            if (tokens[position].type != IDENTIFIER_T) {
                throw std::runtime_error("Syntax Error: identifier expected, you can only get the address of a variable at: "+tokens[position].getLocation().toString());
            }
            //find the variable
            std::string varName = tokens[position].value;
            for (auto & globalVariable : globalVariables) {
                if (globalVariable.name == varName) {
                    if (globalVariable.immediate) {
                        throw std::runtime_error("Syntax Error: you can not get the address of an immediate, they do not exist past compile time. at: "+tokens[position].getLocation().toString());
                    }
                    return std::make_shared<AstVariableAddressExpression>(token.getLocation(), std::make_shared<AstVariable>(token.getLocation(),globalVariable.type,varName, false));
                }
            }
            for (auto & localVariable : localVariables) {
                if (localVariable.name == varName) {
                    return std::make_shared<AstVariableAddressExpression>(token.getLocation(), std::make_shared<AstVariable>(token.getLocation(),localVariable.type,varName, false));
                }
            }
            throw std::runtime_error("Syntax Error: unknown variable name: "+varName+" at: "+tokens[position].getLocation().toString());
        }
        case LOGICAL_NOT_OPERATOR_T:
            position++;
            return std::make_shared<AstLogicalNotExpression>(token.getLocation(),parseExpressionUnary(tokens, position, localVariables));
        case OPEN_PAREN_T: {
            //type cast
            position++;
            validateNotEndOfStreamGeneral(tokens, position, "expression");
            //we must have a valid datatype
            switch (tokens[position].type) {
                case POINTER_DATATYPE_T:
                case INT_DATATYPE_T:
                case FIXED_DATATYPE_T:
                    break;
                default: {//its probably just a grouping symbol so delegate up a level
                    position--;
                    return parseExpressionPrimary(tokens, position, localVariables);
                }
            }
            std::shared_ptr<DataType> dataType = parseDataType(tokens, position);
            validateNotEndOfStreamGeneral(tokens, position, "expression");
            if (tokens[position].type != CLOSE_PAREN_T) {
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax Error: expected ) but got "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
            position++;
            return std::make_shared<AstTypeCastExpression>(token.getLocation(),dataType,parseExpressionUnary(tokens, position, localVariables));
        }
        default:
            return parseExpressionPrimary(tokens, position, localVariables);
    }
}

//precedence 6
static std::shared_ptr<AstExpression> parseExpressionMultiplication(std::vector<LexedToken> &tokens, size_t &position, const std::vector<LocalVariableData> &localVariables) {
    std::shared_ptr<AstExpression> leftExpression = parseExpressionUnary(tokens, position, localVariables);
    bool loop = true;
    while (loop) {
        loop = false;
        validateNotEndOfStreamGeneral(tokens, position, "expression");
        //note fixed point operators need to use the function call versions of these operators
        const LexedToken token = tokens[position];
        switch (tokens[position].type) {
            case MULTIPLY_OPERATOR_T:
                if (leftExpression->getExpressionType()->getTypeId() != FIXED_TYPE_VALUE) {
                    position++;
                    leftExpression = std::make_shared<AstMultiplyExpression>(token.getLocation(),leftExpression,parseExpressionUnary(tokens, position, localVariables));
                    loop=true;
                } else {
                    //__internal_fixed_mpy
                    position++;
                    const std::shared_ptr<AstExpression> rightExpression = parseExpressionUnary(tokens, position, localVariables);
                    if (rightExpression->getExpressionType()->getTypeId() != FIXED_TYPE_VALUE) {
                        throw std::logic_error("Fixed point numbers can only be multiplied by other fixed point numbers. at: "+token.getLocation().toString());
                    }
                    std::vector args = {leftExpression,rightExpression};
                    leftExpression = std::make_shared<AstFunctionCallExpression>(token.getLocation(),"__internal_fixed_mpy",args,std::make_shared<FixedType>());
                    loop = true;
                }
                break;
            case DIVIDE_OPERATOR_T:
                if (leftExpression->getExpressionType()->getTypeId() != FIXED_TYPE_VALUE) {
                    position++;
                    leftExpression = std::make_shared<AstDivideExpression>(token.getLocation(),leftExpression,parseExpressionUnary(tokens, position, localVariables));
                    loop = true;
                } else {
                    //__internal_fixed_div
                    position++;
                    const std::shared_ptr<AstExpression> rightExpression = parseExpressionUnary(tokens, position, localVariables);
                    if (rightExpression->getExpressionType()->getTypeId() != FIXED_TYPE_VALUE) {
                        throw std::logic_error("Fixed point numbers can only be divided by other fixed point numbers. at: "+token.getLocation().toString());
                    }
                    std::vector args = {leftExpression,rightExpression};
                    leftExpression = std::make_shared<AstFunctionCallExpression>(token.getLocation(),"__internal_fixed_div",args,std::make_shared<FixedType>());
                    loop = true;
                }
                break;
            case MODULO_OPERATOR_T:
                if (leftExpression->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
                    throw std::logic_error("Fixed point numbers can not have the modules operation applied to them. at: "+token.getLocation().toString());
                }
                position++;
                leftExpression = std::make_shared<AstModulusExpression>(token.getLocation(),leftExpression,parseExpressionUnary(tokens, position, localVariables));
                loop = true;
                break;
            default: break;
        }
    }
    return leftExpression;
}

//precedence 5
static std::shared_ptr<AstExpression> parseExpressionAddition(std::vector<LexedToken> &tokens, size_t &position, const std::vector<LocalVariableData> &localVariables) {

    std::shared_ptr<AstExpression> leftExpression = parseExpressionMultiplication(tokens, position, localVariables);
    bool loop = true;
    while (loop) {
        loop = false;
        validateNotEndOfStreamGeneral(tokens, position, "expression");
        LexedToken token = tokens[position];
        switch (tokens[position].type) {
            case ADD_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstAddExpression>(token.getLocation(),leftExpression,parseExpressionMultiplication(tokens, position, localVariables));
                loop = true;
                break;
            case SUBTRACT_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstSubtractExpression>(token.getLocation(),leftExpression,parseExpressionMultiplication(tokens, position, localVariables));
                loop = true;
                break;
            default: break;
        }
    }
    return leftExpression;
}

//precedence 4
static std::shared_ptr<AstExpression> parseExpressionBitwise(std::vector<LexedToken> &tokens, size_t &position, const std::vector<LocalVariableData> &localVariables) {
    std::shared_ptr<AstExpression> leftExpression = parseExpressionAddition(tokens, position, localVariables);
    bool loop = true;
    while (loop) {
        loop = false;
        validateNotEndOfStreamGeneral(tokens, position, "expression");

        const LexedToken token = tokens[position];
        switch (tokens[position].type) {
            case LESS_THAN_OPERATOR_T:
                position++;
                validateNotEndOfStreamGeneral(tokens, position, "expression");
                if (tokens[position].type != LESS_THAN_OPERATOR_T) {
                    position--;
                    break;
                }
                position ++;
                validateNotEndOfStreamGeneral(tokens, position, "expression");
                leftExpression = std::make_shared<AstLeftShiftExpression>(token.getLocation(), leftExpression,parseExpressionAddition(tokens, position, localVariables));
                loop = true;
                break;
            case GREATER_THAN_OPERATOR_T:
                position++;
                validateNotEndOfStreamGeneral(tokens, position, "expression");
                if (tokens[position].type != GREATER_THAN_OPERATOR_T) {
                    position--;
                    break;
                }
                position ++;
                validateNotEndOfStreamGeneral(tokens, position, "expression");
                leftExpression = std::make_shared<AstRightShiftExpression>(token.getLocation(), leftExpression,parseExpressionAddition(tokens, position, localVariables));
                loop = true;
                break;
            case BITWISE_AND_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstBitwiseAndExpression>(token.getLocation(),leftExpression,parseExpressionAddition(tokens, position, localVariables));
                loop = true;
                break;
            case BITWISE_OR_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstBitwiseOrExpression>(token.getLocation(),leftExpression,parseExpressionAddition(tokens, position, localVariables));
                loop = true;
                break;
            case BITWISE_XOR_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstBitwiseXorExpression>(token.getLocation(),leftExpression,parseExpressionAddition(tokens, position, localVariables));
                loop = true;
                break;
            default: break;
        }
    }
    return leftExpression;
}

//precedence 3
static std::shared_ptr<AstExpression> parseExpressionCompare(std::vector<LexedToken> &tokens, size_t &position, const std::vector<LocalVariableData> &localVariables) {

    std::shared_ptr<AstExpression> leftExpression = parseExpressionBitwise(tokens, position, localVariables);
    bool loop = true;
    while (loop) {
        loop = false;
        validateNotEndOfStreamGeneral(tokens, position, "expression");

        const LexedToken token = tokens[position];
        switch (tokens[position].type) {
            case GREATER_THAN_OR_EQUAL_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstGreaterThanOrEqualExpression>(token.getLocation(),leftExpression,parseExpressionBitwise(tokens, position, localVariables));
                loop = true;
                break;
            case LESS_THAN_OR_EQUAL_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstLessThanOrEqualExpression>(token.getLocation(),leftExpression,parseExpressionBitwise(tokens, position, localVariables));
                loop = true;
                break;
            case GREATER_THAN_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstGreaterThanExpression>(token.getLocation(),leftExpression,parseExpressionBitwise(tokens, position, localVariables));
                loop = true;
                break;
            case LESS_THAN_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstLessThanExpression>(token.getLocation(),leftExpression,parseExpressionBitwise(tokens, position, localVariables));
                loop = true;
                break;
            default: break;
        }
    }
    return leftExpression;
}


//precedence 2
static std::shared_ptr<AstExpression> parseExpressionEquality(std::vector<LexedToken> &tokens, size_t &position, const std::vector<LocalVariableData> &localVariables) {

    std::shared_ptr<AstExpression> leftExpression = parseExpressionCompare(tokens, position, localVariables);
    bool loop = true;
    while (loop) {
        loop = false;
        validateNotEndOfStreamGeneral(tokens, position, "expression");

        const LexedToken token = tokens[position];
        switch (tokens[position].type) {
            case EQUAL_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstEqualExpression>(token.getLocation(),leftExpression,parseExpressionCompare(tokens, position, localVariables));
                loop = true;
                break;
            case GREATER_THAN_OR_EQUAL_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstNotEqualExpression>(token.getLocation(),leftExpression,parseExpressionCompare(tokens, position, localVariables));
                loop = true;
                break;
            default: break;
        }
    }
    return leftExpression;
}


//precedence 1
static std::shared_ptr<AstExpression> parseExpressionLogical(std::vector<LexedToken> &tokens, size_t &position, const std::vector<LocalVariableData> &localVariables) {

    std::shared_ptr<AstExpression> leftExpression = parseExpressionEquality(tokens, position, localVariables);
    bool loop = true;
    while (loop) {
        loop = false;
        validateNotEndOfStreamGeneral(tokens, position, "expression");

        const LexedToken token = tokens[position];
        switch (tokens[position].type) {
            case LOGICAL_AND_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstLogicalAndExpression>(token.getLocation(),leftExpression,parseExpressionEquality(tokens, position, localVariables));
                loop = true;
                break;
            case LOGICAL_OR_OPERATOR_T:
                position++;
                leftExpression = std::make_shared<AstLogicalOrExpression>(token.getLocation(),leftExpression,parseExpressionEquality(tokens, position, localVariables));
                loop = true;
                break;
            default: break;
        }
    }
    return leftExpression;
}
//    1   || &&             | Logical |
//    2   ==, !=            | Equality |
//    3   <, >, <=, >=      | Comparison |
//    4   & | ^ << >>       | Bitwise |
//    5   +, -              | Addition |
//    6   *, /, %           | Multiplication |
//    7   <- ~ (type) @ !   | Unary |
//    8   ()                | Grouping / calls / literals / variables |
// the bottom gets executed first
std::shared_ptr<AstExpression> parseExpression(std::vector<LexedToken> &tokens, size_t &position,
    std::vector<TokenType> &validEndOfExpressionTokens, const std::vector<LocalVariableData>& localVariables) {

    //delegate down to the lease important level
    std::shared_ptr<AstExpression> expression = parseExpressionLogical(tokens, position, localVariables);
    //verify that the expected end of expression has been reached after returning
    validateNotEndOfStreamGeneral(tokens, position, "expression");
    if (std::ranges::find(validEndOfExpressionTokens,tokens[position].type) == validEndOfExpressionTokens.end()) {
        if (validEndOfExpressionTokens[0] == SEMICOLON_T) {
            //TODO make this appear at the end of the last token not at the beginning of the next
            throw std::runtime_error("Syntax Error: expected ; at: "+tokens[position].getLocation().toString());
        }
        std::stringstream ss;
        ss << tokens[position];
        throw std::runtime_error("Syntax Error: expected end of expression but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
    }
    return expression;
}

static std::shared_ptr<AstNode> parseIdentifierOp(std::vector<LexedToken> &tokens, size_t &position,  const std::vector<LocalVariableData>& localVariables) {
    std::string variableName = tokens[position].value;
    TokenLocationInfo statementLocation = tokens[position].getLocation();
    validateNotEndOfStreamGeneral(tokens, position+1,"set variable");
    //make sure this is a valid variable
    bool varIsImmediate = false;
    std::shared_ptr<DataType> varType = nullptr;
    for (auto & globalVariable : globalVariables) {
        if (globalVariable.name == variableName) {
            if (globalVariable.immediate) {
                //the exception is when there is a pointer vale and we are weighting to the pointed location
                if (tokens[position+1].type != POINTER_VALUE_OPERATOR_T) {
                    throw std::runtime_error("Syntax Error: immediate variables can not be modified. at: "+statementLocation.toString());
                }
                varIsImmediate = true;
            }
            varType = globalVariable.type;
            break;
        }
    }
    if (varType == nullptr) {
        for (auto & localVariable : localVariables) {
            if (localVariable.name == variableName) {
                varType = localVariable.type;
                break;
            }
        }
    }
    if (varType == nullptr) {
        throw std::runtime_error("Syntax error: unknown identifier: '"+variableName+"' at: "+statementLocation.toString());
    }
    TokenLocationInfo variableLocation = tokens[position].getLocation();
    //now figure out what to do about it
    position++;
    TokenLocationInfo operatorLocation = tokens[position].getLocation();
    std::vector expressionEnding = {SEMICOLON_T};
    switch (tokens[position].type) {
        case ASSIGNMENT_OPERATOR_T:
            position ++;
            validateNotEndOfStreamGeneral(tokens, position+1,"set variable");
            return std::make_shared<AstValueAssignmentStatement>(operatorLocation, parseExpression(tokens,position,expressionEnding,localVariables),varType, variableName, false);
        case POINTER_VALUE_OPERATOR_T: {
            //oh boy, there are 3 valid operations for this one, first lets get the express so we can decide which one is valid
            position ++;
            validateNotEndOfStreamGeneral(tokens, position+1,"pointer value");
            std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,expressionEnding,localVariables);

            //if the left is a pointer and the right is the ref type of that pointer
            if (varType->isPointer() && expression->getExpressionType()->typeEqual(varType->getSubType().get())) {
                //  value assignment
                return std::make_shared<AstPointerValueAssignmentStatement>(operatorLocation, varType,variableName,expression);
            }
            //if the right is a pointer and the left is the ref type
            if (expression->getExpressionType()->isPointer() && varType->typeEqual(expression->getExpressionType()->getSubType().get())) {
                //  dereference
                if (varIsImmediate) {
                    throw std::runtime_error("Syntax Error: immediate variables can not be modified. at: "+statementLocation.toString());
                }
                return std::make_shared<AstPointerDereferenceAssignmentStatement>(operatorLocation, variableName, varType, expression);
            }
            //if both are pointers with the same ref type
            if (varType->isPointer() && varType->typeEqual(expression->getExpressionType().get())) {
                //  value to value
                return std::make_shared<AstPointerValueToPointerValueAssignmentStatement>(operatorLocation, variableName, varType, expression);
            }
            throw std::logic_error("Illegal use of pointer value operator. Data types on each side must agree. at: "+statementLocation.toString());
        }
        case ADD_TO_OPERATOR_T: { // +=
            //it is now that I realize i didn't make dedicated nodes for this, so we will have to fake an expression. hopefully optimizations will simplify this later on
            position ++;
            validateNotEndOfStreamGeneral(tokens, position+1,"increment by");
            std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,expressionEnding,localVariables);
            return std::make_shared<AstValueAssignmentStatement>(
                operatorLocation,
                std::make_shared<AstAddExpression>(operatorLocation, std::make_shared<AstVariable>(variableLocation, varType,variableName, false),expression),
                varType,
                variableName,
                false);
        }
        case SUBTRACT_FROM_OPERATOR_T:{ // -=
            position ++;
            validateNotEndOfStreamGeneral(tokens, position+1,"decrease by");
            std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,expressionEnding,localVariables);
            return std::make_shared<AstValueAssignmentStatement>(
                operatorLocation,
                std::make_shared<AstSubtractExpression>(operatorLocation, std::make_shared<AstVariable>(variableLocation, varType,variableName, false),expression),
                varType,
                variableName,
                false);
        }
        case MULTIPLY_WITH_OPERATOR_T:{ // *=
            position ++;
            validateNotEndOfStreamGeneral(tokens, position+1,"multiply by");
            std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,expressionEnding,localVariables);
            if (varType->getTypeId() == FIXED_TYPE_VALUE) {
                if (!expression->getExpressionType()->typeEqual(varType.get())) {
                    throw std::logic_error("Fixed types can only be multiplied by fixed types. at: "+statementLocation.toString());
                }
                std::vector<std::shared_ptr<AstExpression>> args = {std::make_shared<AstVariable>(variableLocation, varType,variableName, false),expression};
                return std::make_shared<AstValueAssignmentStatement>(
                operatorLocation,
                std::make_shared<AstFunctionCallExpression>(operatorLocation, "__internal_fixed_mpy",args,varType),
                varType,
                variableName,
                false);
            }
            return std::make_shared<AstValueAssignmentStatement>(
                operatorLocation,
                std::make_shared<AstMultiplyExpression>(operatorLocation, std::make_shared<AstVariable>(variableLocation, varType,variableName, false),expression),
                varType,
                variableName,
                false);
        }
        case DIVIDE_BY_OPERATOR_T:{ // /=
            position ++;
            validateNotEndOfStreamGeneral(tokens, position+1,"divide by");
            std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,expressionEnding,localVariables);
            if (varType->getTypeId() == FIXED_TYPE_VALUE) {
                if (!expression->getExpressionType()->typeEqual(varType.get())) {
                    throw std::logic_error("Fixed types can only be divided by fixed types. at: "+statementLocation.toString());
                }
                std::vector<std::shared_ptr<AstExpression>> args = {std::make_shared<AstVariable>(variableLocation, varType,variableName, false),expression};
                return std::make_shared<AstValueAssignmentStatement>(
                operatorLocation,
                std::make_shared<AstFunctionCallExpression>(operatorLocation, "__internal_fixed_div",args,varType),
                varType,
                variableName,
                false);
            }
            return std::make_shared<AstValueAssignmentStatement>(
                operatorLocation,
                std::make_shared<AstDivideExpression>(operatorLocation, std::make_shared<AstVariable>(variableLocation, varType,variableName, false),expression),
                varType,
                variableName,
                false);
        }
        case MODULO_BY_OPERATOR_T:{ // %=
            position ++;
            validateNotEndOfStreamGeneral(tokens, position+1,"mod by");
            std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,expressionEnding,localVariables);
            return std::make_shared<AstValueAssignmentStatement>(
                operatorLocation,
                std::make_shared<AstModulusExpression>(operatorLocation, std::make_shared<AstVariable>(variableLocation, varType,variableName, false),expression),
                varType,
                variableName,
                false);
        }

        default: {
            throw std::runtime_error("Syntax error: unknown identifier: '"+tokens[position].getLocation().toString());
        }
    }
}

static std::shared_ptr<AstIfStatementBlock> parseIfBlock(std::vector<LexedToken> & tokens, size_t &position, std::vector<LocalVariableData> localVariables, const std::shared_ptr<DataType> & returnType, bool inLoop);
static std::shared_ptr<AstElseBlock> parseElseBlock(std::vector<LexedToken> & tokens, size_t &position, std::vector<LocalVariableData> localVariables, const std::shared_ptr<DataType> & returnType, bool inLoop);
static std::shared_ptr<AstWhileLoopBlock> parseWhileBlock(std::vector<LexedToken> & tokens, size_t &position, std::vector<LocalVariableData> localVariables, const std::shared_ptr<DataType> & returnType);
static std::shared_ptr<AstDoWhileLoopBlock> parseDoBlock(std::vector<LexedToken> & tokens, size_t &position, std::vector<LocalVariableData> localVariables, const std::shared_ptr<DataType> & returnType);
static std::shared_ptr<AstForLoopBlock> parseForBlock(std::vector<LexedToken> & tokens, size_t &position, std::vector<LocalVariableData> localVariables, const std::shared_ptr<DataType> & returnType);

static std::shared_ptr<AstFunctionDefinitionBlock> parseFunction(std::vector<LexedToken> &tokens, size_t &position, const std::shared_ptr<DataType> &returnType, const std::vector<std::
         shared_ptr<DataType>> &
     parameterTypes, std::vector<std::string> &parameterNames, const TokenLocationInfo &functionLocation, const std::string
     &functionName, bool isInline) {

    std::vector<LocalVariableData> localVariables;
    localVariables.reserve(parameterTypes.size());
    for (size_t i = 0; i < parameterTypes.size(); i++) {
        localVariables.emplace_back(parameterNames[i], parameterTypes[i],true);
    }


    std::vector<std::shared_ptr<AstNode>> nodes;

    while (tokens[position].type != CLOSE_BRACE_T) {
        switch (tokens[position].type) {
            //data type -> local var creation -> optional assignment logic
            case INT_DATATYPE_T:
            case FIXED_DATATYPE_T:
            case POINTER_DATATYPE_T: {
                //parse the data type
                TokenLocationInfo statementLocation = tokens[position].getLocation();
                std::shared_ptr<DataType> variableType = parseDataType(tokens,position);
                if (variableType->getTypeId()==VOID_TYPE_VALUE) {
                    throw std::runtime_error("Syntax error: void type variables are not allowed. at: "+tokens[position].getLocation().toString());
                }
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                //grab identifier
                if (tokens[position].type != IDENTIFIER_T) {
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                std::string variableName = tokens[position].value;
                //make sure this name does not exist in scope
                for (auto &var: globalVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                for (auto &var: localVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                localVariables.emplace_back(variableName,variableType,false);
                //see if there is an assignment
                if (tokens[position].type != ASSIGNMENT_OPERATOR_T) {
                    if (tokens[position].type == SEMICOLON_T) {//declaration with no assignment
                        //variable that is declared but not initialized
                        localVariables.emplace_back(variableName,variableType);
                        position++;
                        break;
                    }
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected = after variable name but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                std::vector endToken = {SEMICOLON_T};
                std::shared_ptr<AstExpression> expression = parseExpression(tokens, position, endToken,localVariables);
                //also validates expression types
                nodes.push_back(std::make_shared<AstValueAssignmentStatement>(statementLocation,expression,variableType,variableName,false));
                position++;
                break;
            }
            //identifier->
            //      function call if followed by (
            //      assignment if followed by =
            //      various dereference if followed by <-
            //      increment or other similar operation
            case IDENTIFIER_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"function");
                if (tokens[position +1 ].type == OPEN_PAREN_T) {
                    //function
                } else {
                    nodes.push_back(parseIdentifierOp(tokens,position,localVariables));
                    position++;
                }
                break;
            //if -> parse if expression
            case IF_KEYWORD_T:
                nodes.push_back(parseIfBlock(tokens, position, localVariables, returnType, false));
                //else -> parse else expression if following an if expression
                position ++;
                validateNotEndOfStreamGeneral(tokens, position+1,"if statement");
                if (tokens[position].type == ELSE_KEYWORD_T) {
                    nodes.push_back(parseElseBlock(tokens, position, localVariables, returnType, false));
                }
                position ++;
                break;
            //while -> parse while loop
            case WHILE_KEYWORD_T:
                nodes.push_back(parseWhileBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //do -> parse do loop
            case DO_KEYWORD_T:
                nodes.push_back(parseDoBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //for -> parse for loop
            case FOR_KEYWORD_T:
                nodes.push_back(parseForBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //return -> potential expression
            case RETURN_KEYWORD_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (returnType->getTypeId()==VOID_TYPE_VALUE) {
                    if (tokens[position].type != SEMICOLON_T) {
                        throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(tokens[position-1].getLocation()));
                } else {
                    TokenLocationInfo statementLocation = tokens[position-1].getLocation();
                    std::vector exprEnd = {SEMICOLON_T};
                    std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,exprEnd,localVariables);
                    if (!dataTypeCompatible(returnType->getTypeId(), expression->getExpressionType()->getTypeId())) {
                        throw std::logic_error("Returned value types does not match return type of this function");
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(statementLocation,expression));
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (tokens[position].type != CLOSE_BRACE_T) {
                    throw std::runtime_error("Syntax Error: return must be the last statement in the scope");
                }
                break;

            default: {
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax Error: unexpected token: "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
        }

    }
    //TODO figure out how to enforce returning a value if the return type is not void
    return std::make_shared<AstFunctionDefinitionBlock>(functionLocation, functionName, returnType, parameterNames, parameterTypes, nodes, localVariables, isInline);
}

std::shared_ptr<AstIfStatementBlock> parseIfBlock(std::vector<LexedToken> & tokens, size_t &position, std::vector<LocalVariableData> localVariables, const std::shared_ptr<DataType> & returnType, bool inLoop) {
    TokenLocationInfo statementLocationIf = tokens[position].getLocation();
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"if statement");
    if (tokens[position].type != OPEN_PAREN_T) {
        throw std::runtime_error("Syntax error: expected ( after if at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"if statement");
    std::vector conditionExpressionEnd = {CLOSE_PAREN_T};
    std::shared_ptr<AstExpression> condition = parseExpression(tokens,position,conditionExpressionEnd,localVariables);
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"if statement");
    if (tokens[position].type != OPEN_BRACE_T) {
        throw std::runtime_error("Syntax error: expected { after if condition at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"if statement");

    std::vector<std::shared_ptr<AstNode>> nodes;

    while (tokens[position].type != CLOSE_BRACE_T) {
        switch (tokens[position].type) {
            //data type -> local var creation -> optional assignment logic
            case INT_DATATYPE_T:
            case FIXED_DATATYPE_T:
            case POINTER_DATATYPE_T: {
                //parse the data type
                TokenLocationInfo statementLocation = tokens[position].getLocation();
                std::shared_ptr<DataType> variableType = parseDataType(tokens,position);
                if (variableType->getTypeId()==VOID_TYPE_VALUE) {
                    throw std::runtime_error("Syntax error: void type variables are not allowed. at: "+tokens[position].getLocation().toString());
                }
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                //grab identifier
                if (tokens[position].type != IDENTIFIER_T) {
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                std::string variableName = tokens[position].value;
                //make sure this name does not exist in scope
                for (auto &var: globalVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                for (auto &var: localVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                localVariables.emplace_back(variableName,variableType,false);
                //see if there is an assignment
                if (tokens[position].type != ASSIGNMENT_OPERATOR_T) {
                    if (tokens[position].type == SEMICOLON_T) {//declaration with no assignment
                        //variable that is declared but not initialized
                        localVariables.emplace_back(variableName,variableType);
                        position++;
                        break;
                    }
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected = after variable name but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                std::vector endToken = {SEMICOLON_T};
                std::shared_ptr<AstExpression> expression = parseExpression(tokens, position, endToken,localVariables);
                //also validates expression types
                nodes.push_back(std::make_shared<AstValueAssignmentStatement>(statementLocation,expression,variableType,variableName,false));
                position++;
                break;
            }
            //identifier->
            //      function call if followed by (
            //      assignment if followed by =
            //      various dereference if followed by <-
            //      increment or other similar operation
            case IDENTIFIER_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"if statement");
                if (tokens[position +1 ].type == OPEN_PAREN_T) {
                    //function
                } else {
                    nodes.push_back(parseIdentifierOp(tokens,position,localVariables));
                    position++;
                }
                break;
            //if -> parse if expression
            case IF_KEYWORD_T:
                nodes.push_back(parseIfBlock(tokens, position, localVariables, returnType, inLoop));
                //else -> parse else expression if following an if expression
                position ++;
                validateNotEndOfStreamGeneral(tokens, position+1,"if statement");
                if (tokens[position].type == ELSE_KEYWORD_T) {
                    nodes.push_back(parseElseBlock(tokens, position, localVariables, returnType, inLoop));
                }
                position ++;
                break;
            //while -> parse while loop
            case WHILE_KEYWORD_T:
                nodes.push_back(parseWhileBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //do -> parse do loop
            case DO_KEYWORD_T:
                nodes.push_back(parseDoBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //for -> parse for loop
            case FOR_KEYWORD_T:
                nodes.push_back(parseForBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //return -> potential expression
            case RETURN_KEYWORD_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (returnType->getTypeId()==VOID_TYPE_VALUE) {
                    if (tokens[position].type != SEMICOLON_T) {
                        throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(tokens[position-1].getLocation()));
                } else {
                    TokenLocationInfo statementLocation = tokens[position-1].getLocation();
                    std::vector exprEnd = {SEMICOLON_T};
                    std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,exprEnd,localVariables);
                    if (!dataTypeCompatible(returnType->getTypeId(), expression->getExpressionType()->getTypeId())) {
                        throw std::logic_error("Returned value types does not match return type of this function");
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(statementLocation,expression));
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (tokens[position].type != CLOSE_BRACE_T) {
                    throw std::runtime_error("Syntax Error: return must be the last statement in the scope");
                }
                break;
            case CONTINUE_KEYWORD_T:
                if (!inLoop) {
                    throw std::runtime_error("Syntax error: continue not allowed here. at: "+tokens[position].getLocation().toString());
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"continue");
                if (tokens[position].type != SEMICOLON_T) {
                    throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                }
                nodes.push_back(std::make_shared<AstContinueLoopStatement>(tokens[position-1].getLocation()));
                position++;
                break;
            case BREAK_KEYWORD_T:
                if (!inLoop) {
                    throw std::runtime_error("Syntax error: break not allowed here. at: "+tokens[position].getLocation().toString());
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"break");
                if (tokens[position].type != SEMICOLON_T) {
                    throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                }
                nodes.push_back(std::make_shared<AstBreakLoopStatement>(tokens[position-1].getLocation()));
                position++;
                break;

            default: {
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax Error: unexpected token: "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
        }

    }
    validateNotEndOfStreamGeneral(tokens, position+1,"if statement");
    bool hasElse = tokens[position+1].type == ELSE_KEYWORD_T;

    return std::make_shared<AstIfStatementBlock>(statementLocationIf, condition, nodes, localVariables, hasElse);
}

std::shared_ptr<AstElseBlock> parseElseBlock(std::vector<LexedToken> & tokens, size_t &position, std::vector<LocalVariableData> localVariables, const std::shared_ptr<DataType> & returnType, bool inLoop) {
    TokenLocationInfo statementLocationIf = tokens[position].getLocation();
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"else statement");
    if (tokens[position].type != OPEN_BRACE_T) {
        throw std::runtime_error("Syntax error: expected { after if condition at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"else statement");

    std::vector<std::shared_ptr<AstNode>> nodes;
    while (tokens[position].type != CLOSE_BRACE_T) {
        switch (tokens[position].type) {
            //data type -> local var creation -> optional assignment logic
            case INT_DATATYPE_T:
            case FIXED_DATATYPE_T:
            case POINTER_DATATYPE_T: {
                //parse the data type
                TokenLocationInfo statementLocation = tokens[position].getLocation();
                std::shared_ptr<DataType> variableType = parseDataType(tokens,position);
                if (variableType->getTypeId()==VOID_TYPE_VALUE) {
                    throw std::runtime_error("Syntax error: void type variables are not allowed. at: "+tokens[position].getLocation().toString());
                }
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                //grab identifier
                if (tokens[position].type != IDENTIFIER_T) {
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                std::string variableName = tokens[position].value;
                //make sure this name does not exist in scope
                for (auto &var: globalVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                for (auto &var: localVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                localVariables.emplace_back(variableName,variableType,false);
                //see if there is an assignment
                if (tokens[position].type != ASSIGNMENT_OPERATOR_T) {
                    if (tokens[position].type == SEMICOLON_T) {//declaration with no assignment
                        //variable that is declared but not initialized
                        localVariables.emplace_back(variableName,variableType);
                        position++;
                        break;
                    }
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected = after variable name but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                std::vector endToken = {SEMICOLON_T};
                std::shared_ptr<AstExpression> expression = parseExpression(tokens, position, endToken,localVariables);
                //also validates expression types
                nodes.push_back(std::make_shared<AstValueAssignmentStatement>(statementLocation,expression,variableType,variableName,false));
                position++;
                break;
            }
            //identifier->
            //      function call if followed by (
            //      assignment if followed by =
            //      various dereference if followed by <-
            //      increment or other similar operation
            case IDENTIFIER_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"else statement");
                if (tokens[position +1 ].type == OPEN_PAREN_T) {
                    //function
                } else {
                    nodes.push_back(parseIdentifierOp(tokens,position,localVariables));
                    position++;
                }
                break;
            //if -> parse if expression
            case IF_KEYWORD_T:
                nodes.push_back(parseIfBlock(tokens, position, localVariables, returnType, inLoop));
                //else -> parse else expression if following an if expression
                position ++;
                validateNotEndOfStreamGeneral(tokens, position+1,"if statement");
                if (tokens[position].type == ELSE_KEYWORD_T) {
                    nodes.push_back(parseElseBlock(tokens, position, localVariables, returnType, inLoop));
                }
                position ++;
                break;
            //while -> parse while loop
            case WHILE_KEYWORD_T:
                nodes.push_back(parseWhileBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //do -> parse do loop
            case DO_KEYWORD_T:
                nodes.push_back(parseDoBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //for -> parse for loop
            case FOR_KEYWORD_T:
                nodes.push_back(parseForBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //return -> potential expression
            case RETURN_KEYWORD_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (returnType->getTypeId()==VOID_TYPE_VALUE) {
                    if (tokens[position].type != SEMICOLON_T) {
                        throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(tokens[position-1].getLocation()));
                } else {
                    TokenLocationInfo statementLocation = tokens[position-1].getLocation();
                    std::vector exprEnd = {SEMICOLON_T};
                    std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,exprEnd,localVariables);
                    if (!dataTypeCompatible(returnType->getTypeId(), expression->getExpressionType()->getTypeId())) {
                        throw std::logic_error("Returned value types does not match return type of this function");
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(statementLocation,expression));
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (tokens[position].type != CLOSE_BRACE_T) {
                    throw std::runtime_error("Syntax Error: return must be the last statement in the scope");
                }
                break;
            case CONTINUE_KEYWORD_T:
                if (!inLoop) {
                    throw std::runtime_error("Syntax error: continue not allowed here. at: "+tokens[position].getLocation().toString());
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"continue");
                if (tokens[position].type != SEMICOLON_T) {
                    throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                }
                nodes.push_back(std::make_shared<AstContinueLoopStatement>(tokens[position-1].getLocation()));
                position++;
                break;
            case BREAK_KEYWORD_T:
                if (!inLoop) {
                    throw std::runtime_error("Syntax error: break not allowed here. at: "+tokens[position].getLocation().toString());
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"break");
                if (tokens[position].type != SEMICOLON_T) {
                    throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                }
                nodes.push_back(std::make_shared<AstBreakLoopStatement>(tokens[position-1].getLocation()));
                position++;
                break;

            default: {
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax Error: unexpected token: "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
        }

    }
    return std::make_shared<AstElseBlock>(statementLocationIf,nodes,localVariables);
}

std::shared_ptr<AstWhileLoopBlock> parseWhileBlock(std::vector<LexedToken> & tokens, size_t &position, std::vector<LocalVariableData> localVariables, const std::shared_ptr<DataType> & returnType) {
    TokenLocationInfo statementLocationWhile = tokens[position].getLocation();
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"while statement");
    if (tokens[position].type != OPEN_PAREN_T) {
        throw std::runtime_error("Syntax error: expected ( after while at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"while statement");
    std::vector conditionExpressionEnd = {CLOSE_PAREN_T};
    std::shared_ptr<AstExpression> condition = parseExpression(tokens,position,conditionExpressionEnd,localVariables);
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"while statement");
    if (tokens[position].type != OPEN_BRACE_T) {
        throw std::runtime_error("Syntax error: expected { after while condition at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"while statement");

    std::vector<std::shared_ptr<AstNode>> nodes;

    while (tokens[position].type != CLOSE_BRACE_T) {
        switch (tokens[position].type) {
            //data type -> local var creation -> optional assignment logic
            case INT_DATATYPE_T:
            case FIXED_DATATYPE_T:
            case POINTER_DATATYPE_T: {
                //parse the data type
                TokenLocationInfo statementLocation = tokens[position].getLocation();
                std::shared_ptr<DataType> variableType = parseDataType(tokens,position);
                if (variableType->getTypeId()==VOID_TYPE_VALUE) {
                    throw std::runtime_error("Syntax error: void type variables are not allowed. at: "+tokens[position].getLocation().toString());
                }
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                //grab identifier
                if (tokens[position].type != IDENTIFIER_T) {
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                std::string variableName = tokens[position].value;
                //make sure this name does not exist in scope
                for (auto &var: globalVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                for (auto &var: localVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                localVariables.emplace_back(variableName,variableType,false);
                //see if there is an assignment
                if (tokens[position].type != ASSIGNMENT_OPERATOR_T) {
                    if (tokens[position].type == SEMICOLON_T) {//declaration with no assignment
                        //variable that is declared but not initialized
                        localVariables.emplace_back(variableName,variableType);
                        position++;
                        break;
                    }
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected = after variable name but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                std::vector endToken = {SEMICOLON_T};
                std::shared_ptr<AstExpression> expression = parseExpression(tokens, position, endToken,localVariables);
                //also validates expression types
                nodes.push_back(std::make_shared<AstValueAssignmentStatement>(statementLocation,expression,variableType,variableName,false));
                position++;
                break;
            }
            //identifier->
            //      function call if followed by (
            //      assignment if followed by =
            //      various dereference if followed by <-
            //      increment or other similar operation
            case IDENTIFIER_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"while statement");
                if (tokens[position +1 ].type == OPEN_PAREN_T) {
                    //function
                } else {
                    nodes.push_back(parseIdentifierOp(tokens,position,localVariables));
                    position++;
                }
                break;
            //if -> parse if expression
            case IF_KEYWORD_T:
                nodes.push_back(parseIfBlock(tokens, position, localVariables, returnType, true));
                //else -> parse else expression if following an if expression
                position ++;
                validateNotEndOfStreamGeneral(tokens, position+1,"if statement");
                if (tokens[position].type == ELSE_KEYWORD_T) {
                    nodes.push_back(parseElseBlock(tokens, position, localVariables, returnType, true));
                }
                position ++;
                break;
            //while -> parse while loop
            case WHILE_KEYWORD_T:
                nodes.push_back(parseWhileBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //do -> parse do loop
            case DO_KEYWORD_T:
                nodes.push_back(parseDoBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //for -> parse for loop
            case FOR_KEYWORD_T:
                nodes.push_back(parseForBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //return -> potential expression
            case RETURN_KEYWORD_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (returnType->getTypeId()==VOID_TYPE_VALUE) {
                    if (tokens[position].type != SEMICOLON_T) {
                        throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(tokens[position-1].getLocation()));
                } else {
                    TokenLocationInfo statementLocation = tokens[position-1].getLocation();
                    std::vector exprEnd = {SEMICOLON_T};
                    std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,exprEnd,localVariables);
                    if (!dataTypeCompatible(returnType->getTypeId(), expression->getExpressionType()->getTypeId())) {
                        throw std::logic_error("Returned value types does not match return type of this function");
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(statementLocation,expression));
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (tokens[position].type != CLOSE_BRACE_T) {
                    throw std::runtime_error("Syntax Error: return must be the last statement in the scope");
                }
                break;
            case CONTINUE_KEYWORD_T:
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"continue");
                if (tokens[position].type != SEMICOLON_T) {
                    throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                }
                nodes.push_back(std::make_shared<AstContinueLoopStatement>(tokens[position-1].getLocation()));
                position++;
                break;
            case BREAK_KEYWORD_T:
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"break");
                if (tokens[position].type != SEMICOLON_T) {
                    throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                }
                nodes.push_back(std::make_shared<AstBreakLoopStatement>(tokens[position-1].getLocation()));
                position++;
                break;

            default: {
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax Error: unexpected token: "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
        }
    }
    return std::make_shared<AstWhileLoopBlock>(statementLocationWhile,condition, nodes, localVariables);
}
std::shared_ptr<AstDoWhileLoopBlock> parseDoBlock(std::vector<LexedToken> & tokens, size_t &position, std::vector<LocalVariableData> localVariables, const std::shared_ptr<DataType> & returnType) {
    TokenLocationInfo statementLocationWhile = tokens[position].getLocation();
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"do statement");

    if (tokens[position].type != OPEN_BRACE_T) {
        throw std::runtime_error("Syntax error: expected { after do at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"do statement");

    std::vector<std::shared_ptr<AstNode>> nodes;

    while (tokens[position].type != CLOSE_BRACE_T) {
        switch (tokens[position].type) {
            //data type -> local var creation -> optional assignment logic
            case INT_DATATYPE_T:
            case FIXED_DATATYPE_T:
            case POINTER_DATATYPE_T: {
                //parse the data type
                TokenLocationInfo statementLocation = tokens[position].getLocation();
                std::shared_ptr<DataType> variableType = parseDataType(tokens,position);
                if (variableType->getTypeId()==VOID_TYPE_VALUE) {
                    throw std::runtime_error("Syntax error: void type variables are not allowed. at: "+tokens[position].getLocation().toString());
                }
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                //grab identifier
                if (tokens[position].type != IDENTIFIER_T) {
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                std::string variableName = tokens[position].value;
                //make sure this name does not exist in scope
                for (auto &var: globalVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                for (auto &var: localVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                localVariables.emplace_back(variableName,variableType,false);
                //see if there is an assignment
                if (tokens[position].type != ASSIGNMENT_OPERATOR_T) {
                    if (tokens[position].type == SEMICOLON_T) {//declaration with no assignment
                        //variable that is declared but not initialized
                        localVariables.emplace_back(variableName,variableType);
                        position++;
                        break;
                    }
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected = after variable name but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                std::vector endToken = {SEMICOLON_T};
                std::shared_ptr<AstExpression> expression = parseExpression(tokens, position, endToken,localVariables);
                //also validates expression types
                nodes.push_back(std::make_shared<AstValueAssignmentStatement>(statementLocation,expression,variableType,variableName,false));
                position++;
                break;
            }
            //identifier->
            //      function call if followed by (
            //      assignment if followed by =
            //      various dereference if followed by <-
            //      increment or other similar operation
            case IDENTIFIER_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"do statement");
                if (tokens[position +1 ].type == OPEN_PAREN_T) {
                    //function
                } else {
                    nodes.push_back(parseIdentifierOp(tokens,position,localVariables));
                    position++;
                }
                break;
            //if -> parse if expression
            case IF_KEYWORD_T:
                nodes.push_back(parseIfBlock(tokens, position, localVariables, returnType, true));
                //else -> parse else expression if following an if expression
                position ++;
                validateNotEndOfStreamGeneral(tokens, position+1,"if statement");
                if (tokens[position].type == ELSE_KEYWORD_T) {
                    nodes.push_back(parseElseBlock(tokens, position, localVariables, returnType, true));
                }
                position ++;
                break;
            //while -> parse while loop
            case WHILE_KEYWORD_T:
                nodes.push_back(parseWhileBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //do -> parse do loop
            case DO_KEYWORD_T:
                nodes.push_back(parseDoBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //for -> parse for loop
            case FOR_KEYWORD_T:
                nodes.push_back(parseForBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //return -> potential expression
            case RETURN_KEYWORD_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (returnType->getTypeId()==VOID_TYPE_VALUE) {
                    if (tokens[position].type != SEMICOLON_T) {
                        throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(tokens[position-1].getLocation()));
                } else {
                    TokenLocationInfo statementLocation = tokens[position-1].getLocation();
                    std::vector exprEnd = {SEMICOLON_T};
                    std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,exprEnd,localVariables);
                    if (!dataTypeCompatible(returnType->getTypeId(), expression->getExpressionType()->getTypeId())) {
                        throw std::logic_error("Returned value types does not match return type of this function");
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(statementLocation,expression));
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (tokens[position].type != CLOSE_BRACE_T) {
                    throw std::runtime_error("Syntax Error: return must be the last statement in the scope");
                }
                break;
            case CONTINUE_KEYWORD_T:
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"continue");
                if (tokens[position].type != SEMICOLON_T) {
                    throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                }
                nodes.push_back(std::make_shared<AstContinueLoopStatement>(tokens[position-1].getLocation()));
                position++;
                break;
            case BREAK_KEYWORD_T:
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"break");
                if (tokens[position].type != SEMICOLON_T) {
                    throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                }
                nodes.push_back(std::make_shared<AstBreakLoopStatement>(tokens[position-1].getLocation()));
                position++;
                break;

            default: {
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax Error: unexpected token: "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
        }
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"do statement");
    if (tokens[position].type != WHILE_KEYWORD_T) {
        throw std::runtime_error("Syntax error: expected while after } at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"do statement");
    if (tokens[position].type != OPEN_PAREN_T) {
        throw std::runtime_error("Syntax error: expected ( after while at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"do statement");
    std::vector conditionExpressionEnd = {CLOSE_PAREN_T};
    std::shared_ptr<AstExpression> condition = parseExpression(tokens,position,conditionExpressionEnd,localVariables);
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"do statement");
    if (tokens[position].type == SEMICOLON_T) {
        throw std::runtime_error("Syntax error: expected ; after ) at: "+tokens[position].getLocation().toString());
    }
    return std::make_shared<AstDoWhileLoopBlock>(statementLocationWhile,nodes,condition,localVariables);
}

std::shared_ptr<AstNode> miniParse(std::vector<LexedToken> & tokens, size_t position, std::vector<LocalVariableData>& localVariables) {
    switch (tokens[position].type) {
        //data type -> local var creation -> optional assignment logic
        case INT_DATATYPE_T:
        case FIXED_DATATYPE_T:
        case POINTER_DATATYPE_T: {
            //parse the data type
            TokenLocationInfo statementLocation = tokens[position].getLocation();
            std::shared_ptr<DataType> variableType = parseDataType(tokens,position);
            if (variableType->getTypeId()==VOID_TYPE_VALUE) {
                throw std::runtime_error("Syntax error: void type variables are not allowed. at: "+tokens[position].getLocation().toString());
            }
            validateNotEndOfStreamGeneral(tokens, position,"local variable");
            //grab identifier
            if (tokens[position].type != IDENTIFIER_T) {
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
            std::string variableName = tokens[position].value;
            //make sure this name does not exist in scope
            for (auto &var: globalVariables) {
                if (var.name == variableName) {
                    throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                }
            }
            for (auto &var: localVariables) {
                if (var.name == variableName) {
                    throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                }
            }
            position++;
            validateNotEndOfStreamGeneral(tokens, position,"local variable");
            localVariables.emplace_back(variableName,variableType,false);
            //see if there is an assignment
            if (tokens[position].type != ASSIGNMENT_OPERATOR_T) {
                if (tokens[position].type == SEMICOLON_T) {//declaration with no assignment
                    //variable that is declared but not initialized
                    localVariables.emplace_back(variableName,variableType);
                    position++;
                    return nullptr;
                }
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax error: expected = after variable name but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
            position++;
            validateNotEndOfStreamGeneral(tokens, position,"local variable");
            std::vector endToken = {SEMICOLON_T};
            std::shared_ptr<AstExpression> expression = parseExpression(tokens, position, endToken,localVariables);
            //also validates expression types
            std::shared_ptr<AstNode> node =  std::make_shared<AstValueAssignmentStatement>(statementLocation,expression,variableType,variableName,false);
            position++;
            return node;
        }
        //identifier->
        //      function call if followed by (
        //      assignment if followed by =
        //      various dereference if followed by <-
        //      increment or other similar operation
        case IDENTIFIER_T:
            validateNotEndOfStreamGeneral(tokens, position+1,"for statement");
            if (tokens[position +1 ].type == OPEN_PAREN_T) {//make sure this consumes the semi colon at the end
                //function
                throw std::runtime_error("not implemented");
            } else {
                std::shared_ptr<AstNode> node = parseIdentifierOp(tokens,position,localVariables);
                position++;
                return node;
            }
        case SEMICOLON_T:
            return nullptr;

        default: {
            std::stringstream ss;
            ss << tokens[position];
            throw std::runtime_error("Syntax Error: unexpected token: "+ss.str()+" at: "+tokens[position].getLocation().toString());
        }
    }
}

std::shared_ptr<AstForLoopBlock> parseForBlock(std::vector<LexedToken> & tokens, size_t &position, std::vector<LocalVariableData> localVariables, const std::shared_ptr<DataType> & returnType) {
    TokenLocationInfo statementLocationFor = tokens[position].getLocation();
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"for statement");
    if (tokens[position].type != OPEN_PAREN_T) {
        throw std::runtime_error("Syntax error: expected ( after while at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"for statement");
    //init
    std::shared_ptr<AstNode> initializer = miniParse(tokens,position, localVariables);
    std::vector conditionExpressionEnd = {SEMICOLON_T};
    std::shared_ptr<AstExpression> condition = parseExpression(tokens,position,conditionExpressionEnd,localVariables);
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"for statement");
    //step
    std::shared_ptr<AstNode> increment = miniParse(tokens,position, localVariables);//note: there will need to be a ; before the )
    validateNotEndOfStreamGeneral(tokens, position,"for statement");
    if (tokens[position].type != CLOSE_PAREN_T) {
        throw std::runtime_error("Syntax error: expected ) after for condition at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"for statement");
    if (tokens[position].type != OPEN_BRACE_T) {
        throw std::runtime_error("Syntax error: expected { after for condition at: "+tokens[position].getLocation().toString());
    }
    position++;
    validateNotEndOfStreamGeneral(tokens, position,"for statement");

    std::vector<std::shared_ptr<AstNode>> nodes;

    while (tokens[position].type != CLOSE_BRACE_T) {
        switch (tokens[position].type) {
            //data type -> local var creation -> optional assignment logic
            case INT_DATATYPE_T:
            case FIXED_DATATYPE_T:
            case POINTER_DATATYPE_T: {
                //parse the data type
                TokenLocationInfo statementLocation = tokens[position].getLocation();
                std::shared_ptr<DataType> variableType = parseDataType(tokens,position);
                if (variableType->getTypeId()==VOID_TYPE_VALUE) {
                    throw std::runtime_error("Syntax error: void type variables are not allowed. at: "+tokens[position].getLocation().toString());
                }
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                //grab identifier
                if (tokens[position].type != IDENTIFIER_T) {
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected identifier after data type but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                std::string variableName = tokens[position].value;
                //make sure this name does not exist in scope
                for (auto &var: globalVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                for (auto &var: localVariables) {
                    if (var.name == variableName) {
                        throw std::runtime_error("Syntax error: variable name declared multiple times, second instance at: "+tokens[position].getLocation().toString());
                    }
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                localVariables.emplace_back(variableName,variableType,false);
                //see if there is an assignment
                if (tokens[position].type != ASSIGNMENT_OPERATOR_T) {
                    if (tokens[position].type == SEMICOLON_T) {//declaration with no assignment
                        //variable that is declared but not initialized
                        localVariables.emplace_back(variableName,variableType);
                        position++;
                        break;
                    }
                    std::stringstream ss;
                    ss << tokens[position];
                    throw std::runtime_error("Syntax error: expected = after variable name but got: "+ss.str()+" at: "+tokens[position].getLocation().toString());
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"local variable");
                std::vector endToken = {SEMICOLON_T};
                std::shared_ptr<AstExpression> expression = parseExpression(tokens, position, endToken,localVariables);
                //also validates expression types
                nodes.push_back(std::make_shared<AstValueAssignmentStatement>(statementLocation,expression,variableType,variableName,false));
                position++;
                break;
            }
            //identifier->
            //      function call if followed by (
            //      assignment if followed by =
            //      various dereference if followed by <-
            //      increment or other similar operation
            case IDENTIFIER_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"for statement");
                if (tokens[position +1 ].type == OPEN_PAREN_T) {
                    //function
                } else {
                    nodes.push_back(parseIdentifierOp(tokens,position,localVariables));
                    position++;
                }
                break;
            //if -> parse if expression
            case IF_KEYWORD_T:
                nodes.push_back(parseIfBlock(tokens, position, localVariables, returnType, true));
                //else -> parse else expression if following an if expression
                position ++;
                validateNotEndOfStreamGeneral(tokens, position+1,"if statement");
                if (tokens[position].type == ELSE_KEYWORD_T) {
                    nodes.push_back(parseElseBlock(tokens, position, localVariables, returnType, true));
                }
                position ++;
                break;
            //while -> parse while loop
            case WHILE_KEYWORD_T:
                nodes.push_back(parseWhileBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //do -> parse do loop
            case DO_KEYWORD_T:
                nodes.push_back(parseDoBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //for -> parse for loop
            case FOR_KEYWORD_T:
                nodes.push_back(parseForBlock(tokens, position, localVariables, returnType));
                position ++;
                break;
            //return -> potential expression
            case RETURN_KEYWORD_T:
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (returnType->getTypeId()==VOID_TYPE_VALUE) {
                    if (tokens[position].type != SEMICOLON_T) {
                        throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(tokens[position-1].getLocation()));
                } else {
                    TokenLocationInfo statementLocation = tokens[position-1].getLocation();
                    std::vector exprEnd = {SEMICOLON_T};
                    std::shared_ptr<AstExpression> expression = parseExpression(tokens,position,exprEnd,localVariables);
                    if (!dataTypeCompatible(returnType->getTypeId(), expression->getExpressionType()->getTypeId())) {
                        throw std::logic_error("Returned value types does not match return type of this function");
                    }
                    nodes.push_back(std::make_shared<AstReturnStatement>(statementLocation,expression));
                }
                position++;
                validateNotEndOfStreamGeneral(tokens, position+1,"return");
                if (tokens[position].type != CLOSE_BRACE_T) {
                    throw std::runtime_error("Syntax Error: return must be the last statement in the scope");
                }
                break;
            case CONTINUE_KEYWORD_T:
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"continue");
                if (tokens[position].type != SEMICOLON_T) {
                    throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                }
                nodes.push_back(std::make_shared<AstContinueLoopStatement>(tokens[position-1].getLocation()));
                position++;
                break;
            case BREAK_KEYWORD_T:
                position++;
                validateNotEndOfStreamGeneral(tokens, position,"break");
                if (tokens[position].type != SEMICOLON_T) {
                    throw std::runtime_error("Syntax error: expected ; at: "+tokens[position].getLocation().toString());
                }
                nodes.push_back(std::make_shared<AstBreakLoopStatement>(tokens[position-1].getLocation()));
                position++;
                break;

            default: {
                std::stringstream ss;
                ss << tokens[position];
                throw std::runtime_error("Syntax Error: unexpected token: "+ss.str()+" at: "+tokens[position].getLocation().toString());
            }
        }
    }

    return std::make_shared<AstForLoopBlock>(statementLocationFor,initializer,condition,increment,nodes,localVariables);
}