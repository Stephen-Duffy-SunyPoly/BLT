#include "ast_nodes.hpp"

#include <ranges>

std::vector<std::shared_ptr<AstNode>> AstNumberLiteral::getNodes() {
    return {};
}

std::string AstNumberLiteral::toString() {
    if (dataType->getTypeId() == FIXED_TYPE_VALUE) {
        return "Constant fixed value: " + std::to_string(fixedValue);
    }
    return "Constant value: "+std::to_string(intValue);
}

std::shared_ptr<AstNode> AstNumberLiteral::deepCopy() {
    if (dataType->getTypeId() == FIXED_TYPE_VALUE) {
        return std::make_shared<AstNumberLiteral>(getLocation(), dataType, fixedValue);
    }
    return std::make_shared<AstNumberLiteral>(getLocation(), dataType, intValue);
}

std::shared_ptr<DataType> AstNumberLiteral::getExpressionType() {
    return dataType;
}

std::shared_ptr<AstExpression> AstNumberLiteral::resolve() {
    //return a deep copy to ensure memory safety (dont make a new shared pointer of this because it could result in a double free later)
    return std::static_pointer_cast<AstExpression>(deepCopy());
}

bool AstNumberLiteral::isCompileTimeValue() {
    return true;
}

std::shared_ptr<void> AstNumberLiteral::getValue() {
    if (dataType->getTypeId() == FIXED_TYPE_VALUE) {
        return std::shared_ptr<void>(new float(fixedValue));
    }
    return std::shared_ptr<void>(new int(intValue));
}

std::vector<std::shared_ptr<AstNode>> AstVariable::getNodes() {
    return {};
}

std::string AstVariable::toString() {
    return "variable: "+name;
}

std::shared_ptr<AstNode> AstVariable::deepCopy() {
    //if it is a regular variable
    if (!immediate) {
        return std::make_shared<AstVariable>(getLocation(), dataType, name,false);
    }
    //if it is a compile time immediate
    if (immediate && assembleImmediate) {
        return std::make_shared<AstVariable>(getLocation(), dataType, name,true);
    }
    //it is now certainly a regular immediate, but of what type?
    if (dataType->getTypeId() == FIXED_TYPE_VALUE) {
        return std::make_shared<AstVariable>(getLocation(), dataType, name,fixedValue);
    }
    return std::make_shared<AstVariable>(getLocation(), dataType, name,intValue);

}

std::shared_ptr<DataType> AstVariable::getExpressionType() {
    return dataType;
}

std::shared_ptr<AstExpression> AstVariable::resolve() {
    if (immediate && !assembleImmediate) {
        //return a number
        if (dataType->getTypeId() == FIXED_TYPE_VALUE) {
            return std::make_shared<AstNumberLiteral>(getLocation(), dataType, fixedValue);
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), dataType, intValue);
    }
    return nullptr;
}

bool AstVariable::isCompileTimeValue() {
    return immediate && !assembleImmediate;
}

std::shared_ptr<void> AstVariable::getValue() {
    if (immediate && !assembleImmediate) {
        //return a number
        if (dataType->getTypeId() == FIXED_TYPE_VALUE) {
            return std::shared_ptr<void>(new float(fixedValue));
        }
        return std::shared_ptr<void>(new int(intValue));
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstAddExpression::getNodes() {
    return {left,right};
}

std::string AstAddExpression::toString() {
    return "AddExpression";
}

std::shared_ptr<AstNode> AstAddExpression::deepCopy() {
    return std::make_shared<AstAddExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy()
    ));
}

std::shared_ptr<DataType> AstAddExpression::getExpressionType() {
    return left->getExpressionType();
}

std::shared_ptr<AstExpression> AstAddExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        bool fixed = left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE;
        if (fixed) {
            const float leftValue = *std::static_pointer_cast<float>(left->getValue());
            const float rightValue = *std::static_pointer_cast<float>(right->getValue());
            const float result = leftValue + rightValue;
            if (result > 255.99609375f) {
                //TODO check if warnings should be printed
                std::cerr << "WARNING: Compile time fixed point value overflow at: " + getLocation().toString()<<std::endl;
            }
            return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
        }
        //if not a fixed type expression
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        int result = leftValue + rightValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstSubtractExpression::getNodes() {
    return {left,right};
}

std::string AstSubtractExpression::toString() {
    return "SubtractExpression";
}

std::shared_ptr<AstNode> AstSubtractExpression::deepCopy() {
    return std::make_shared<AstSubtractExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy()
    ));
}

std::shared_ptr<DataType> AstSubtractExpression::getExpressionType() {
    return left->getExpressionType();
}

std::shared_ptr<AstExpression> AstSubtractExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        bool fixed = left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE;
        if (fixed) {
            const float leftValue = *std::static_pointer_cast<float>(left->getValue());
            const float rightValue = *std::static_pointer_cast<float>(right->getValue());
            const float result = leftValue - rightValue;
            if (result > 255.99609375f) {
                //TODO check if warnings should be printed
                std::cerr << "WARNING: Compile time fixed point value overflow at: " + getLocation().toString()<<std::endl;
            }
            return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
        }
        //if not a fixed type expression
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        int result = leftValue - rightValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstMultiplyExpression::getNodes() {
    return {left,right};
}

std::string AstMultiplyExpression::toString() {
    return "MultiplyExpression";
}

std::shared_ptr<AstNode> AstMultiplyExpression::deepCopy() {
    return std::make_shared<AstMultiplyExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstMultiplyExpression::getExpressionType() {
    return left->getExpressionType();
}

std::shared_ptr<AstExpression> AstMultiplyExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        int result = leftValue * rightValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstDivideExpression::getNodes() {
    return {left,right};
}

std::string AstDivideExpression::toString() {
    return "DivideExpression";
}

std::shared_ptr<AstNode> AstDivideExpression::deepCopy() {
    return std::make_shared<AstDivideExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstDivideExpression::getExpressionType() {
    return left->getExpressionType();
}

std::shared_ptr<AstExpression> AstDivideExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        int result = leftValue / rightValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstModulusExpression::getNodes() {
    return {left,right};
}

std::string AstModulusExpression::toString() {
    return "ModulusExpression";
}

std::shared_ptr<AstNode> AstModulusExpression::deepCopy() {
    return std::make_shared<AstModulusExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstModulusExpression::getExpressionType() {
    return left->getExpressionType(); // should just be int for this one
}

std::shared_ptr<AstExpression> AstModulusExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        int result = leftValue % rightValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstLeftShiftExpression::getNodes() {
    return {left,right};
}

std::string AstLeftShiftExpression::toString() {
    return "LeftShiftExpression";
}

std::shared_ptr<AstNode> AstLeftShiftExpression::deepCopy() {
    return std::make_shared<AstLeftShiftExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstLeftShiftExpression::getExpressionType() {
    return left->getExpressionType();
}

std::shared_ptr<AstExpression> AstLeftShiftExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        int result = leftValue << rightValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstRightShiftExpression::getNodes() {
    return {left,right};
}

std::string AstRightShiftExpression::toString() {
    return "RightShiftExpression";
}

std::shared_ptr<AstNode> AstRightShiftExpression::deepCopy() {
    return std::make_shared<AstRightShiftExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstRightShiftExpression::getExpressionType() {
    return left->getExpressionType();
}

std::shared_ptr<AstExpression> AstRightShiftExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        int result = leftValue >> rightValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstPointerDerefExpression::getNodes() {
    return {pointer};
}

std::string AstPointerDerefExpression::toString() {
    return "PointerValueExpression";
}

std::shared_ptr<AstNode> AstPointerDerefExpression::deepCopy() {
    return std::make_shared<AstPointerDerefExpression>(getLocation(),std::static_pointer_cast<AstExpression>(pointer->deepCopy()));
}

std::shared_ptr<DataType> AstPointerDerefExpression::getExpressionType() {
    return pointer->getExpressionType()->getSubType();
}

std::shared_ptr<AstExpression> AstPointerDerefExpression::resolve() {
    const std::shared_ptr<AstExpression> tmp = pointer->resolve();
    if (tmp != nullptr) {
        pointer = tmp;
    }
    //this expression type cannot be resolved at compile time
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstNegateExpression::getNodes() {
    return {value};
}

std::string AstNegateExpression::toString() {
    return "NegateExpression";
}

std::shared_ptr<AstNode> AstNegateExpression::deepCopy() {
    return std::make_shared<AstNegateExpression>(getLocation(),std::static_pointer_cast<AstExpression>(value->deepCopy()));
}

std::shared_ptr<DataType> AstNegateExpression::getExpressionType() {
    return value->getExpressionType();
}

std::shared_ptr<AstExpression> AstNegateExpression::resolve() {
    std::shared_ptr<AstExpression> tmp = value->resolve();
    if (tmp != nullptr) {
        value = tmp;
    }
    //check if both sides values are currently known
    if (value->isCompileTimeValue()) {
        //combine them
        const int leftValue = *std::static_pointer_cast<int>(value->getValue());
        int result = -leftValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), value->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstBitwiseAndExpression::getNodes() {
    return {left,right};
}

std::string AstBitwiseAndExpression::toString() {
    return "BitwiseAndExpression";
}

std::shared_ptr<AstNode> AstBitwiseAndExpression::deepCopy() {
    return std::make_shared<AstBitwiseAndExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstBitwiseAndExpression::getExpressionType() {
    return left->getExpressionType();
}

std::shared_ptr<AstExpression> AstBitwiseAndExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        int result = leftValue & rightValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstBitwiseOrExpression::getNodes() {
    return {left, right};
}

std::string AstBitwiseOrExpression::toString() {
    return "BitwiseOrExpression";
}

std::shared_ptr<AstNode> AstBitwiseOrExpression::deepCopy() {
    return std::make_shared<AstBitwiseOrExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstBitwiseOrExpression::getExpressionType() {
    return left->getExpressionType();
}

std::shared_ptr<AstExpression> AstBitwiseOrExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        int result = leftValue | rightValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstBitwiseXorExpression::getNodes() {
    return {left, right};
}

std::string AstBitwiseXorExpression::toString() {
    return "BitwiseXorExpression";
}

std::shared_ptr<AstNode> AstBitwiseXorExpression::deepCopy() {
    return std::make_shared<AstBitwiseXorExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstBitwiseXorExpression::getExpressionType() {
    return left->getExpressionType();
}

std::shared_ptr<AstExpression> AstBitwiseXorExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        int result = leftValue ^ rightValue;
        if (result > 65535) {
            //TODO check if warnings should be printed
            std::cerr << "WARNING: Compile time value overflow at: " + getLocation().toString()<<std::endl;
        }
        return std::make_shared<AstNumberLiteral>(getLocation(), left->getExpressionType(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstTypeCastExpression::getNodes() {
    return {data};
}

std::string AstTypeCastExpression::toString() {
    return "TypeCastExpression";
}

std::shared_ptr<AstNode> AstTypeCastExpression::deepCopy() {
    return std::make_shared<AstTypeCastExpression>(getLocation(),typeOut,std::static_pointer_cast<AstExpression>(data->deepCopy()));
}

std::shared_ptr<DataType> AstTypeCastExpression::getExpressionType() {
    return typeOut;
}

std::shared_ptr<AstExpression> AstTypeCastExpression::resolve() {
    std::shared_ptr<AstExpression> tmp = data->resolve();
    if (tmp != nullptr) {
        data = tmp;
    }
    if (data->isCompileTimeValue()) {

        if (data->getExpressionType()->getTypeId() == INT_TYPE_VALUE && typeOut->getTypeId() == FIXED_TYPE_VALUE) {
            //int -> fixed
            float result = static_cast<float>(*std::static_pointer_cast<int>(data->getValue()));
            return std::make_shared<AstNumberLiteral>(getLocation(), typeOut, result);
        } else if (data->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE && typeOut->getTypeId() == INT_TYPE_VALUE) {
            //fixed -> int
            int result = static_cast<int>(*std::static_pointer_cast<float>(data->getValue()));
            return std::make_shared<AstNumberLiteral>(getLocation(), typeOut, result);
        } else {
            //other
            return data;
        }
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstVariableAddressExpression::getNodes() {
    return {variable};
}

std::string AstVariableAddressExpression::toString() {
    return "VariableAddressExpression";
}

std::shared_ptr<AstNode> AstVariableAddressExpression::deepCopy() {
    return std::make_shared<AstVariableAddressExpression>(getLocation(),std::static_pointer_cast<AstVariable>(variable->deepCopy()));
}

std::shared_ptr<DataType> AstVariableAddressExpression::getExpressionType() {
    return std::make_shared<PointerType>(variable->getExpressionType());
}

std::shared_ptr<AstExpression> AstVariableAddressExpression::resolve() {
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstFunctionCallExpression::getNodes() {
    std::vector<std::shared_ptr<AstNode>> nodes;
    nodes.reserve(arguments.size());
    for (auto &exp: arguments) {
        nodes.push_back(exp);
    }
    return nodes;
}

std::string AstFunctionCallExpression::toString() {
    return "FunctionCallExpression: "+functionName;
}

std::shared_ptr<AstNode> AstFunctionCallExpression::deepCopy() {
    std::vector<std::shared_ptr<AstExpression>> copyArguments;
    copyArguments.reserve(arguments.size());
    for (auto &arg : arguments) {
        copyArguments.push_back(std::static_pointer_cast<AstExpression>(arg->deepCopy()));
    }
    return std::make_shared<AstFunctionCallExpression>(getLocation(),functionName,copyArguments,likelyReturnType);
}

std::shared_ptr<DataType> AstFunctionCallExpression::getExpressionType() {
    return likelyReturnType;
}

std::shared_ptr<AstExpression> AstFunctionCallExpression::resolve() {
    for (auto & argument : arguments) {
        std::shared_ptr<AstExpression> tmp = argument->resolve();
        if (tmp != nullptr) {
            argument = tmp;
        }
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstGreaterThanOrEqualExpression::getNodes() {
    return {left,right};
}

std::string AstGreaterThanOrEqualExpression::toString() {
    return "GreaterThanOrEqualExpression";
}

std::shared_ptr<AstNode> AstGreaterThanOrEqualExpression::deepCopy() {
    return std::make_shared<AstGreaterThanOrEqualExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstGreaterThanOrEqualExpression::getExpressionType() {
    return std::make_shared<IntType>();
}

std::shared_ptr<AstExpression> AstGreaterThanOrEqualExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        bool fixed = left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE;
        if (fixed) {
            const float leftValue = *std::static_pointer_cast<float>(left->getValue());
            const float rightValue = *std::static_pointer_cast<float>(right->getValue());
            const int result = leftValue >= rightValue;
            return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
        }
        //if not a fixed type expression
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        const int result = leftValue >= rightValue;
        return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstGreaterThanExpression::getNodes() {
    return {left,right};
}

std::string AstGreaterThanExpression::toString() {
    return "GreaterThanExpression";
}

std::shared_ptr<AstNode> AstGreaterThanExpression::deepCopy() {
    return std::make_shared<AstGreaterThanExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstGreaterThanExpression::getExpressionType() {
    return std::make_shared<IntType>();
}

std::shared_ptr<AstExpression> AstGreaterThanExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        bool fixed = left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE;
        if (fixed) {
            const float leftValue = *std::static_pointer_cast<float>(left->getValue());
            const float rightValue = *std::static_pointer_cast<float>(right->getValue());
            const int result = leftValue > rightValue;
            return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
        }
        //if not a fixed type expression
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        const int result = leftValue > rightValue;
        return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstLessThanOrEqualExpression::getNodes() {
    return getNodes();
}

std::string AstLessThanOrEqualExpression::toString() {
    return "LessThanOrEqualExpression";
}

std::shared_ptr<AstNode> AstLessThanOrEqualExpression::deepCopy() {
    return std::make_shared<AstLessThanOrEqualExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstLessThanOrEqualExpression::getExpressionType() {
    return std::make_shared<IntType>();
}

std::shared_ptr<AstExpression> AstLessThanOrEqualExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        bool fixed = left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE;
        if (fixed) {
            const float leftValue = *std::static_pointer_cast<float>(left->getValue());
            const float rightValue = *std::static_pointer_cast<float>(right->getValue());
            const int result = leftValue <= rightValue;
            return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
        }
        //if not a fixed type expression
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        const int result = leftValue <= rightValue;
        return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstLessThanExpression::getNodes() {
    return {left,right};
}

std::string AstLessThanExpression::toString() {
    return "LessThanExpression";
}

std::shared_ptr<AstNode> AstLessThanExpression::deepCopy() {
    return std::make_shared<AstLessThanExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstLessThanExpression::getExpressionType() {
    return std::make_shared<IntType>();
}

std::shared_ptr<AstExpression> AstLessThanExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        bool fixed = left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE;
        if (fixed) {
            const float leftValue = *std::static_pointer_cast<float>(left->getValue());
            const float rightValue = *std::static_pointer_cast<float>(right->getValue());
            const int result = leftValue < rightValue;
            return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
        }
        //if not a fixed type expression
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        const int result = leftValue < rightValue;
        return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstEqualExpression::getNodes() {
    return {left,right};
}

std::string AstEqualExpression::toString() {
    return "EqualExpression";
}

std::shared_ptr<AstNode> AstEqualExpression::deepCopy() {
    return std::make_shared<AstEqualExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstEqualExpression::getExpressionType() {
    return std::make_shared<IntType>();
}

std::shared_ptr<AstExpression> AstEqualExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        bool fixed = left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE;
        if (fixed) {
            const float leftValue = *std::static_pointer_cast<float>(left->getValue());
            const float rightValue = *std::static_pointer_cast<float>(right->getValue());
            const int result = leftValue == rightValue;
            return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
        }
        //if not a fixed type expression
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        const int result = leftValue == rightValue;
        return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstNotEqualExpression::getNodes() {
    return {left,right};
}

std::string AstNotEqualExpression::toString() {
    return "NotEqualExpression";
}

std::shared_ptr<AstNode> AstNotEqualExpression::deepCopy() {
    return std::make_shared<AstNotEqualExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstNotEqualExpression::getExpressionType() {
    return std::make_shared<IntType>();
}

std::shared_ptr<AstExpression> AstNotEqualExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //combine them
        bool fixed = left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE;
        if (fixed) {
            const float leftValue = *std::static_pointer_cast<float>(left->getValue());
            const float rightValue = *std::static_pointer_cast<float>(right->getValue());
            const int result = leftValue != rightValue;
            return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
        }
        //if not a fixed type expression
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        const int result = leftValue != rightValue;
        return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstLogicalAndExpression::getNodes() {
    return {left,right};
}

std::string AstLogicalAndExpression::toString() {
    return "LogicalAndExpression";
}

std::shared_ptr<AstNode> AstLogicalAndExpression::deepCopy() {
    return std::make_shared<AstLogicalAndExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
    );
}

std::shared_ptr<DataType> AstLogicalAndExpression::getExpressionType() {
    return std::make_shared<IntType>();
}

std::shared_ptr<AstExpression> AstLogicalAndExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //if not a fixed type expression
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        const int result = leftValue && rightValue;
        return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstLogicalOrExpression::getNodes() {
    return {left,right};
}

std::string AstLogicalOrExpression::toString() {
    return "LogicalOrExpression";
}

std::shared_ptr<AstNode> AstLogicalOrExpression::deepCopy() {
    return std::make_shared<AstLogicalOrExpression>(getLocation(),
        std::static_pointer_cast<AstExpression>(left->deepCopy()),
        std::static_pointer_cast<AstExpression>(right->deepCopy())
        );
}

std::shared_ptr<DataType> AstLogicalOrExpression::getExpressionType() {
    return std::make_shared<IntType>();
}

std::shared_ptr<AstExpression> AstLogicalOrExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = left->resolve();
    if (tmp != nullptr) {
        left = tmp;
    }
    tmp = right->resolve();
    if (tmp != nullptr) {
        right = tmp;
    }
    //check if both sides values are currently known
    if (left->isCompileTimeValue() && right->isCompileTimeValue()) {
        //if not a fixed type expression
        const int leftValue = *std::static_pointer_cast<int>(left->getValue());
        const int rightValue = *std::static_pointer_cast<int>(right->getValue());
        const int result = leftValue || rightValue;
        return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstLogicalNotExpression::getNodes() {
    return {data};
}

std::string AstLogicalNotExpression::toString() {
    return "LogicalNotExpression";
}

std::shared_ptr<AstNode> AstLogicalNotExpression::deepCopy() {
    return std::make_shared<AstLogicalNotExpression>(getLocation(),std::static_pointer_cast<AstExpression>(data->deepCopy()));
}

std::shared_ptr<DataType> AstLogicalNotExpression::getExpressionType() {
    return std::make_shared<IntType>();
}

std::shared_ptr<AstExpression> AstLogicalNotExpression::resolve() {
    //attempt resolution of both branches
    std::shared_ptr<AstExpression> tmp = data->resolve();
    if (tmp != nullptr) {
        data = tmp;
    }
    //check if both sides values are currently known
    if (data->isCompileTimeValue()) {
        //if not a fixed type expression
        const int datatValue = *std::static_pointer_cast<int>(data->getValue());
        const int result = !datatValue;
        return std::make_shared<AstNumberLiteral>(getLocation(), std::make_shared<IntType>(), result);
    }
    return nullptr;
}

std::vector<std::shared_ptr<AstNode>> AstValueAssignmentStatement::getNodes() {
    return {expression};
}

std::string AstValueAssignmentStatement::toString() {
    return "ValueAssignmentStatement";
}

std::shared_ptr<AstNode> AstValueAssignmentStatement::deepCopy() {
    return std::make_shared<AstValueAssignmentStatement>(getLocation(),
        std::static_pointer_cast<AstExpression>(expression->deepCopy()),
        valueType,varName,immediateValue
    );
}

std::vector<std::shared_ptr<AstNode>> AstPointerValueAssignmentStatement::getNodes() {
    return {expression};
}

std::string AstPointerValueAssignmentStatement::toString() {
    return "PointerValueAssignmentStatement";
}

std::shared_ptr<AstNode> AstPointerValueAssignmentStatement::deepCopy() {
    return std::make_shared<AstPointerValueAssignmentStatement>(getLocation(),pointerType,varName, std::static_pointer_cast<AstExpression>(expression->deepCopy()));
}

std::vector<std::shared_ptr<AstNode>> AstPointerDereferenceAssignmentStatement::getNodes() {
    return {expression};
}

std::string AstPointerDereferenceAssignmentStatement::toString() {
    return "PointerDereferenceAssignmentStatement";
}

std::shared_ptr<AstNode> AstPointerDereferenceAssignmentStatement::deepCopy() {
    return std::make_shared<AstPointerDereferenceAssignmentStatement>(getLocation(),varName, varType, std::static_pointer_cast<AstExpression>(expression->deepCopy()));
}

std::vector<std::shared_ptr<AstNode>> AstPointerValueToPointerValueAssignmentStatement::getNodes() {
    return {expression};
}

std::string AstPointerValueToPointerValueAssignmentStatement::toString() {
    return "PointerValueToPointerValueAssignmentStatement";
}

std::shared_ptr<AstNode> AstPointerValueToPointerValueAssignmentStatement::deepCopy() {
    return std::make_shared<AstPointerValueToPointerValueAssignmentStatement>(getLocation(),varName, pointerType, std::static_pointer_cast<AstExpression>(expression->deepCopy()));
}

std::vector<std::shared_ptr<AstNode>> AstBreakLoopStatement::getNodes() {
    return {};
}

std::string AstBreakLoopStatement::toString() {
    return "BreakLoopStatement";
}

std::shared_ptr<AstNode> AstBreakLoopStatement::deepCopy() {
    return std::make_shared<AstBreakLoopStatement>(getLocation());
}

std::vector<std::shared_ptr<AstNode>> AstContinueLoopStatement::getNodes() {
    return {};
}

std::string AstContinueLoopStatement::toString() {
    return "ContinueLoopStatement";
}

std::shared_ptr<AstNode> AstContinueLoopStatement::deepCopy() {
    return std::make_shared<AstContinueLoopStatement>(getLocation());
}

std::vector<std::shared_ptr<AstNode>> AstReturnStatement::getNodes() {
    if (expression == nullptr) {
        return {};
    }
    return {expression};
}

std::string AstReturnStatement::toString() {
    return "ReturnStatement";
}

std::shared_ptr<AstNode> AstReturnStatement::deepCopy() {
    if (expression == nullptr) {
        return std::make_shared<AstReturnStatement>(getLocation());
    }
    return std::make_shared<AstReturnStatement>(getLocation(),std::static_pointer_cast<AstExpression>(expression->deepCopy()));
}

std::vector<std::shared_ptr<AstNode>> AstFunctionDefinitionBlock::getNodes() {
    return statements;
}

std::string AstFunctionDefinitionBlock::toString() {
    return "FunctionDefinitionBlock";
}

std::shared_ptr<AstNode> AstFunctionDefinitionBlock::deepCopy() {
    std::vector<std::shared_ptr<AstNode>> children;
    children.reserve(statements.size());
    for (const auto& child :statements) {
        children.push_back(child->deepCopy());
    }
    return std::make_shared<AstFunctionDefinitionBlock>(getLocation(),name, returnType,parameterNames,parameterTypes,children,localVariables, isInline);
}

//note that the first statement will be the condition in this situation
std::vector<std::shared_ptr<AstNode>> AstIfStatementBlock::getNodes() {
    std::vector<std::shared_ptr<AstNode>> allNodes;
    allNodes.reserve(statements.size()+1);
    allNodes.push_back(condition);
    for (const auto& statement : statements) {
        allNodes.push_back(statement);
    }
    return allNodes;
}

std::string AstIfStatementBlock::toString() {
    return "IfStatementBlock";
}

std::shared_ptr<AstNode> AstIfStatementBlock::deepCopy() {
    std::vector<std::shared_ptr<AstNode>> children;
    children.reserve(statements.size());
    for (const auto& child :statements) {
        children.push_back(child->deepCopy());
    }
    return std::make_shared<AstIfStatementBlock>(getLocation(), std::static_pointer_cast<AstExpression>(condition->deepCopy()), children, localVariables, hasElseBlock);
}

std::vector<std::shared_ptr<AstNode>> AstElseBlock::getNodes() {
    return statements;
}

std::string AstElseBlock::toString() {
    return "ElseBlock";
}

std::shared_ptr<AstNode> AstElseBlock::deepCopy() {
    std::vector<std::shared_ptr<AstNode>> children;
    children.reserve(statements.size());
    for (const auto& child :statements) {
        children.push_back(child->deepCopy());
    }
    return std::make_shared<AstElseBlock>(getLocation(),children, localVariables);
}

std::vector<std::shared_ptr<AstNode>> AstWhileLoopBlock::getNodes() {
    std::vector<std::shared_ptr<AstNode>> allNodes;
    allNodes.reserve(statements.size()+1);
    allNodes.push_back(condition);
    for (const auto& statement : statements) {
        allNodes.push_back(statement);
    }
    return allNodes;
}

std::string AstWhileLoopBlock::toString() {
    return "WhileLoopBlock";
}

std::shared_ptr<AstNode> AstWhileLoopBlock::deepCopy() {
    std::vector<std::shared_ptr<AstNode>> children;
    children.reserve(statements.size());
    for (const auto& child :statements) {
        children.push_back(child->deepCopy());
    }
    return std::make_shared<AstWhileLoopBlock>(getLocation(),std::static_pointer_cast<AstExpression>(condition->deepCopy()) ,children, localVariables);
}

std::vector<std::shared_ptr<AstNode>> AstDoWhileLoopBlock::getNodes() {
    std::vector<std::shared_ptr<AstNode>> allNodes;
    allNodes.reserve(statements.size()+1);
    allNodes.push_back(condition);
    for (const auto& statement : statements) {
        allNodes.push_back(statement);
    }
    return allNodes;
}

std::string AstDoWhileLoopBlock::toString() {
    return "DoWhileLoopBlock";
}

std::shared_ptr<AstNode> AstDoWhileLoopBlock::deepCopy() {
    std::vector<std::shared_ptr<AstNode>> children;
    children.reserve(statements.size());
    for (const auto& child :statements) {
        children.push_back(child->deepCopy());
    }
    return std::make_shared<AstDoWhileLoopBlock>(getLocation() ,children,std::static_pointer_cast<AstExpression>(condition->deepCopy()), localVariables);
}

std::vector<std::shared_ptr<AstNode>> AstForLoopBlock::getNodes() {
    std::vector<std::shared_ptr<AstNode>> allNodes;

    if (initializer !=  nullptr) {
        allNodes.push_back(initializer);
    }
    allNodes.push_back(condition);
    if (increment !=  nullptr) {
        allNodes.push_back(increment);
    }
    for (const auto& statement : statements) {
        allNodes.push_back(statement);
    }
    return allNodes;
}

std::string AstForLoopBlock::toString() {
    return "ForLoopBlock";
}

std::shared_ptr<AstNode> AstForLoopBlock::deepCopy() {
    std::vector<std::shared_ptr<AstNode>> children;
    children.reserve(statements.size());
    for (const auto& child :statements) {
        children.push_back(child->deepCopy());
    }
    return std::make_shared<AstForLoopBlock>(getLocation(),initializer->deepCopy(), std::static_pointer_cast<AstExpression>(condition->deepCopy()), increment->deepCopy(), children, localVariables);

}