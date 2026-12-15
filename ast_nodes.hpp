#pragma once
#include <stdexcept>
#include <utility>

#include "ast_base.hpp"

class AstNumberLiteral : public AstExpression {
    std::shared_ptr<DataType> dataType;
    int intValue = 0;
    float fixedValue = 0;
public:
    explicit AstNumberLiteral(const TokenLocationInfo &location, std::shared_ptr<DataType> dataType, const int value)
        : AstExpression(location), dataType(std::move(dataType)), intValue(value) {
    }
    explicit AstNumberLiteral(const TokenLocationInfo &location, std::shared_ptr<DataType> dataType, const float value)
        : AstExpression(location), dataType(std::move(dataType)), fixedValue(value) {
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
    bool isCompileTimeValue() override;
    std::shared_ptr<void> getValue() override;
};

class AstVariable: public AstExpression {
    std::shared_ptr<DataType> dataType;
    std::string name;
    bool immediate = false;
    bool assembleImmediate = false;
    int intValue = 0;
    float fixedValue = 0;
public:
    explicit AstVariable(const TokenLocationInfo &location, std::shared_ptr<DataType> dataType, std::string name, const bool immediate):
        AstExpression(location), dataType(std::move(dataType)), name(std::move(name)), immediate(immediate) {
        if (this->immediate) {
            assembleImmediate = true;
        }
    }
    explicit AstVariable(const TokenLocationInfo &location, std::shared_ptr<DataType> dataType, std::string name, const int value):
        AstExpression(location), dataType(std::move(dataType)), name(std::move(name)), immediate(true),intValue(value) {}

    explicit AstVariable(const TokenLocationInfo &location, std::shared_ptr<DataType> dataType, std::string name, const float value):
        AstExpression(location), dataType(std::move(dataType)), name(std::move(name)), immediate(true),fixedValue(value) {}

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
    bool isCompileTimeValue() override;
    std::shared_ptr<void> getValue() override;
};

class AstAddExpression: public AstExpression {
    std::shared_ptr<AstExpression> left;
    std::shared_ptr<AstExpression> right;
public:
    explicit AstAddExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left, std::shared_ptr<AstExpression> right):
        AstExpression(location), left(std::move(left)), right(std::move(right)) {
        //validate the param are of valid types
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("AddExpression: Attempted to create add expression with incompatible types at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstSubtractExpression: public AstExpression {
    std::shared_ptr<AstExpression> left;
    std::shared_ptr<AstExpression> right;
public:
    explicit AstSubtractExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left, std::shared_ptr<AstExpression> right):
        AstExpression(location), left(std::move(left)), right(std::move(right)) {
        //validate the param are of valid types
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("SubtractExpression: Attempted to create subtract expression with incompatible types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstMultiplyExpression: public AstExpression {
    std::shared_ptr<AstExpression> left;
    std::shared_ptr<AstExpression> right;
public:
    explicit AstMultiplyExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left, std::shared_ptr<AstExpression> right):
       AstExpression(location), left(std::move(left)), right(std::move(right)) {
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("MultiplyExpression: Attempted to create multiply expression with incompatible types at: "+location.toString());
        }
        if (this->left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("Attempted to use regular multiply expression for fixed point multiplication! at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstDivideExpression: public AstExpression {
    std::shared_ptr<AstExpression> left;
    std::shared_ptr<AstExpression> right;
public:
    explicit AstDivideExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left, std::shared_ptr<AstExpression> right):
        AstExpression(location), left(std::move(left)), right(std::move(right)) {
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("DivideExpression: Attempted to create divide expression with incompatible types at: "+location.toString());
        }
        if (this->left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("Attempted to use regular divide expression for fixed point division! at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstModulusExpression: public AstExpression {
    std::shared_ptr<AstExpression> left;
    std::shared_ptr<AstExpression> right;
public:
    explicit AstModulusExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left, std::shared_ptr<AstExpression> right):
        AstExpression(location), left(std::move(left)), right(std::move(right)) {
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("ModulusExpression: Attempted to create modulus expression with incompatible types at: "+location.toString());
        }
        if (this->left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("Attempted to use modulus operation on fixed type value! at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};


class AstLeftShiftExpression : public AstExpression {
    std::shared_ptr<AstExpression> left;
    std::shared_ptr<AstExpression> right;
public:
    explicit AstLeftShiftExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left, std::shared_ptr<AstExpression> right):
        AstExpression(location), left(std::move(left)), right(std::move(right)) {
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("LeftShiftExpression: Attempted to create left shift expression with incompatible types at: "+location.toString());
        }
        if (this->left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("Attempted to use left shift operation on fixed type value! at: "+location.toString());
        }
        if (this->right->getExpressionType()->getTypeId() == POINTER_TYPE_VALUE) {
            throw std::logic_error("Attempted to bit shift a value by a pinter at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstRightShiftExpression : public AstExpression {
    std::shared_ptr<AstExpression> left;
    std::shared_ptr<AstExpression> right;
public:
    explicit AstRightShiftExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left, std::shared_ptr<AstExpression> right):
        AstExpression(location), left(std::move(left)), right(std::move(right)) {
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("RightShiftExpression: Attempted to create right shift expression with incompatible types at: "+location.toString());
        }
        if (this->left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("Attempted to use right shift operation on fixed type value! at: "+location.toString());
        }
        if (this->right->getExpressionType()->getTypeId() == POINTER_TYPE_VALUE) {
            throw std::logic_error("Attempted to bit shift a value by a pinter at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstPointerDerefExpression : public AstExpression {
    std::shared_ptr<AstExpression> pointer;
public:
    explicit AstPointerDerefExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> pointer):
    AstExpression(location), pointer(std::move(pointer)) {
        if (this->pointer->getExpressionType()->getTypeId() != POINTER_TYPE_VALUE) {
            throw std::logic_error("Attempted to dereference a value that is not a pointer! at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstNegateExpression : public AstExpression {
    std::shared_ptr<AstExpression> value;
public:
    explicit AstNegateExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> value):
        AstExpression(location), value(std::move(value)) {
        if (this->value->getExpressionType()->getTypeId() != INT_TYPE_VALUE) {
            throw std::logic_error("only int type data can be negated at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstBitwiseAndExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstBitwiseAndExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
        AstExpression(location), left(std::move(left)), right(std::move(right)) {
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("BitwiseAndExpression: Attempted to create subtract expression with incompatible types at: "+location.toString());
        }
        if (this->left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("Attempted to use bitwise and operation on fixed type value! at: "+location.toString());
        }
        if (this->right->getExpressionType()->getTypeId() == POINTER_TYPE_VALUE) {
            throw std::logic_error("Attempted to and a value with a pinter at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstBitwiseOrExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstBitwiseOrExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
        AstExpression(location), left(std::move(left)), right(std::move(right)) {
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("BitwiseOrExpression: Attempted to create subtract expression with incompatible types at: "+location.toString());
        }
        if (this->left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("Attempted to use bitwise or operation on fixed type value! at: "+location.toString());
        }
        if (this->right->getExpressionType()->getTypeId() == POINTER_TYPE_VALUE) {
            throw std::logic_error("Attempted to or a value with a pinter at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstBitwiseXorExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstBitwiseXorExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
        AstExpression(location), left(std::move(left)), right(std::move(right)) {
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("BitwiseXorExpression: Attempted to create subtract expression with incompatible types at: "+location.toString());
        }
        if (this->left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("Attempted to use bitwise xor operation on fixed type value! at: "+location.toString());
        }
        if (this->right->getExpressionType()->getTypeId() == POINTER_TYPE_VALUE) {
            throw std::logic_error("Attempted to xor a value with a pinter at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstTypeCastExpression : public AstExpression {
    std::shared_ptr<AstExpression> data;
    std::shared_ptr<DataType> typeOut;
public:
    explicit AstTypeCastExpression(const TokenLocationInfo &location, std::shared_ptr<DataType> typeOut, std::shared_ptr<AstExpression> data):
    AstExpression(location), data(std::move(data)), typeOut(std::move(typeOut)) {
        if (this->typeOut->getTypeId() == FIXED_TYPE_VALUE && this->data->getExpressionType()->getTypeId() == POINTER_TYPE_VALUE) {
            throw std::logic_error("Attempted to cast from pointer to fixed at: "+location.toString());
        }
        if (this->typeOut->getTypeId() == POINTER_TYPE_VALUE && this->data->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("Attempted to cast from fixed to pointer at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstVariableAddressExpression : public AstExpression {
    std::shared_ptr<AstVariable> variable;
public:
    explicit AstVariableAddressExpression(const TokenLocationInfo &location, std::shared_ptr<AstVariable> variable):
        AstExpression(location), variable(std::move(variable)) {}//parse time validation

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstFunctionCallExpression : public AstExpression {
    std::string functionName;
    std::vector<std::shared_ptr<AstExpression>> arguments;
    std::shared_ptr<DataType> likelyReturnType;//note: at the time of parsing we will not know the actual return type if thus function. we will just have our best guess based on context
public:
    explicit AstFunctionCallExpression(const TokenLocationInfo &location, std::string functionName, std::vector<std::shared_ptr<AstExpression>> arguments, std::shared_ptr<DataType> likelyReturnType):
        AstExpression(location), functionName(std::move(functionName)), arguments(std::move(arguments)), likelyReturnType(std::move(likelyReturnType)) {}

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstGreaterThanOrEqualExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstGreaterThanOrEqualExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
    AstExpression(location), left(std::move(left)), right(std::move(right)) {
        //validate the param are of valid types
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("GreaterThanOrEqualExpression: Attempted to create gte expression with incompatible types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstGreaterThanExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstGreaterThanExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
    AstExpression(location), left(std::move(left)), right(std::move(right)) {
        //validate the param are of valid types
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("GreaterThanExpression: Attempted to create gt expression with incompatible types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstLessThanOrEqualExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstLessThanOrEqualExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
    AstExpression(location), left(std::move(left)), right(std::move(right)) {
        //validate the param are of valid types
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("LessThanOrEqualExpression: Attempted to create lte expression with incompatible types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstLessThanExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstLessThanExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
    AstExpression(location), left(std::move(left)), right(std::move(right)) {
        //validate the param are of valid types
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("LessThanExpression: Attempted to create lt expression with incompatible types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstEqualExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstEqualExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
    AstExpression(location), left(std::move(left)), right(std::move(right)) {
        //validate the param are of valid types
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("EqualsExpression: Attempted to create equals expression with incompatible types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstNotEqualExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstNotEqualExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
    AstExpression(location), left(std::move(left)), right(std::move(right)) {
        //validate the param are of valid types
        if (!dataTypeCompatible(this->left->getExpressionType().get(), this->right->getExpressionType().get())) {
            throw std::logic_error("NotEqualExpression: Attempted to create not equal expression with incompatible types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstLogicalAndExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstLogicalAndExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
    AstExpression(location), left(std::move(left)), right(std::move(right)) {
        //validate the param are of valid types
        if (this->left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE || this->right->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("LogicalAndExpression: Attempted to create logical and expression with incompatible types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstLogicalOrExpression : public AstExpression {
    std::shared_ptr<AstExpression> left, right;
public:
    explicit AstLogicalOrExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> left,std::shared_ptr<AstExpression> right):
    AstExpression(location), left(std::move(left)), right(std::move(right)) {
        //validate the param are of valid types
        if (this->left->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE || this->right->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("LogicalOrExpression: Attempted to create logical or expression with incompatible types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstLogicalNotExpression : public AstExpression {
    std::shared_ptr<AstExpression> data;
public:
    explicit AstLogicalNotExpression(const TokenLocationInfo &location, std::shared_ptr<AstExpression> data):
    AstExpression(location), data(std::move(data)) {
        if (this->data->getExpressionType()->getTypeId() == FIXED_TYPE_VALUE) {
            throw std::logic_error("LogicalNotExpression: Attempted to create logical not expression with incompatible types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
    std::shared_ptr<DataType> getExpressionType() override;
    std::shared_ptr<AstExpression> resolve() override;
};

class AstValueAssignmentStatement: public AstNode {
    std::string varName;
    std::shared_ptr<DataType> valueType;
    std::shared_ptr<AstExpression> expression;
    bool immediateValue;
public:
    explicit AstValueAssignmentStatement(const TokenLocationInfo &location, std::shared_ptr<AstExpression> expression, std::shared_ptr<DataType> valueType, const std::string& varName,bool immediateValue):
        AstNode(location), expression(std::move(expression)), valueType(std::move(valueType)),varName(varName), immediateValue(immediateValue) {
        if (!dataTypeCompatible(this->valueType->getTypeId(), this->expression->getExpressionType()->getTypeId())) {
            throw std::logic_error("ValueAssignmentStatement: Attempted to assign variable to incompatible value type: "+location.toString());
        }
        if (immediateValue) {
            auto resolved = this->expression->resolve();
            if (resolved != nullptr && resolved->isCompileTimeValue()) {
                this->expression = resolved;
            } else {
                throw std::logic_error("Immediates must be resolvable at compile time. at: "+location.toString());
            }
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

//take the value of an expression and store it in a pointer
class AstPointerValueAssignmentStatement: public AstNode {
    std::string varName; // left hand side
    std::shared_ptr<DataType> pointerType; //type pointed to by left hand side
    std::shared_ptr<AstExpression> expression; //right hand side
public:
    explicit AstPointerValueAssignmentStatement(const TokenLocationInfo &location, std::shared_ptr<DataType> pointerType, const std::string& varName, std::shared_ptr<AstExpression> expression):
        AstNode(location), pointerType(std::move(pointerType)), varName(varName), expression(std::move(expression)) {
        //type validation
        if (!this->pointerType->isPointer()) {
            throw std::runtime_error("Parser selected incorrect usage of pointer value operator(str) at: "+location.toString());
        }
        std::shared_ptr<DataType> referenceType = this->pointerType->getSubType();
        std::shared_ptr<DataType> expressionType = this->expression->getExpressionType();
        if (!referenceType->typeEqual(expressionType.get())) {
            //if the types do not match exactly, check if they are similar
            if (referenceType->isPointer() && expressionType->isPointer()) {
                //if both sides relate to pointer they must match exactly. at this point they would not so error
                throw std::logic_error("Attempted to assign pointer value to incompatible type at: "+location.toString());
            }
            //but first check if this is pointer value to pointer value
            if (!dataTypeCompatible(referenceType->getTypeId(), expressionType->getTypeId())) {
                throw std::logic_error("Attempted to assign pointer value to incompatible type at: "+location.toString());
            }
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

//take value at a pointer expression and dereference it to a variable
class AstPointerDereferenceAssignmentStatement: public AstNode {
    std::string varName; // left hand side
    std::shared_ptr<DataType> varType; //left hand side type
    std::shared_ptr<AstExpression> expression;
public:
    explicit AstPointerDereferenceAssignmentStatement(const TokenLocationInfo &location, std::string varName,std::shared_ptr<DataType> varType, std::shared_ptr<AstExpression> expression):
    AstNode(location), varName(std::move(varName)), varType(std::move(varType)), expression(std::move(expression)) {
        //check if the right hand side is a pointer
        if (!this->expression->getExpressionType()->isPointer()) {
            throw std::runtime_error("Parser selected incorrect usage of pointer value operator(deref) at: "+location.toString());
        }
        const std::shared_ptr<DataType> referenceType = this->expression->getExpressionType()->getSubType();
        if (!this->varType->typeEqual(referenceType.get())) {
            throw std::logic_error("Attempted to dereference pointer value to incompatible type at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};


//take the value at a pointer expression and store it in a different pointer
class AstPointerValueToPointerValueAssignmentStatement: public AstNode {
    std::string varName; //left hand side
    std::shared_ptr<DataType> pointerType;//left hand type
    std::shared_ptr<AstExpression> expression;//right hand side
public:
    explicit AstPointerValueToPointerValueAssignmentStatement(const TokenLocationInfo &location,std::string varName, std::shared_ptr<DataType> pointerType, std::shared_ptr<AstExpression> expression):
    AstNode(location), varName(std::move(varName)), pointerType(std::move(pointerType)), expression(std::move(expression)) {
        //check they are both pointers
        if (!this->pointerType->isPointer() || !this->expression->getExpressionType()->isPointer()) {
            throw std::runtime_error("Parser selected incorrect usage of pointer value operator(p2p) at: "+location.toString());
        }
        //make sure they both reference the same type
        std::shared_ptr<DataType> referenceTypeLeft = this->pointerType->getSubType();
        std::shared_ptr<DataType> referenceTypeRight = this->expression->getExpressionType()->getSubType();
        if (!referenceTypeLeft->typeEqual(referenceTypeRight.get())) {
            throw std::logic_error("Attempted to copy a value from one pointer to another who reference different types at: "+location.toString());
        }
    }
    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

class AstBreakLoopStatement: public AstNode {
    public:
    explicit AstBreakLoopStatement(const TokenLocationInfo &location):AstNode(location){}

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

class AstContinueLoopStatement: public AstNode {
    public:
    explicit AstContinueLoopStatement(const TokenLocationInfo &location):AstNode(location){}

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

class AstReturnStatement: public AstNode {
    std::shared_ptr<AstExpression> expression;

    public:
    explicit AstReturnStatement(const TokenLocationInfo &location):AstNode(location){}
    explicit AstReturnStatement(const TokenLocationInfo &location, std::shared_ptr<AstExpression> expression):AstNode(location), expression(std::move(expression)) {}

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

class AstFunctionDefinitionBlock : public AstNode {
    std::string name;
    std::shared_ptr<DataType> returnType;
    std::vector<std::string> parameterNames;
    std::vector<std::shared_ptr<DataType>> parameterTypes;
    bool isInline;
    std::vector<std::shared_ptr<AstNode>> statements;
    std::vector<LocalVariableData> localVariables;

    public:
    explicit AstFunctionDefinitionBlock(const TokenLocationInfo &location, std::string name, std::shared_ptr<DataType> returnType, std::vector<std::string> parameterNames,std::vector<std::shared_ptr<DataType>> parameterTypes, std::vector<std::shared_ptr<AstNode>> statements,std::vector<LocalVariableData> localVariables , bool isInline):
    AstNode(location), name(std::move(name)), returnType(std::move(returnType)), parameterNames(std::move(parameterNames)),parameterTypes(std::move(parameterTypes)) ,isInline(isInline), statements(std::move(statements)), localVariables(std::move(localVariables)) {
        if (this->parameterNames.size() != this->parameterTypes.size()) {
            throw std::runtime_error("Parser passed different number of parameter names and types for function declared at: "+location.toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

class AstIfStatementBlock: public AstNode {
    std::shared_ptr<AstExpression> condition;
    bool hasElseBlock;
    std::vector<std::shared_ptr<AstNode>> statements;
    std::vector<LocalVariableData> localVariables;
    public:
    explicit AstIfStatementBlock(const TokenLocationInfo &location, std::shared_ptr<AstExpression> condition, std::vector<std::shared_ptr<AstNode>> statements, std::vector<LocalVariableData> localVariables, bool hasElseBlock):
        AstNode(location), condition(std::move(condition)), hasElseBlock(hasElseBlock), statements(std::move(statements)), localVariables(std::move(localVariables)) {
        if (this->condition->getExpressionType()->getTypeId() == VOID_TYPE_VALUE) {
            throw std::logic_error("If statement conditions may not return a void type. at: "+this->condition->getLocation().toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

class AstElseBlock: public AstNode {
    std::vector<std::shared_ptr<AstNode>> statements;
    std::vector<LocalVariableData> localVariables;
    public:
    explicit AstElseBlock(const TokenLocationInfo &location, std::vector<std::shared_ptr<AstNode>> statements, std::vector<LocalVariableData> localVariables):
    AstNode(location), statements(std::move(statements)), localVariables(std::move(localVariables)) {}

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

class AstWhileLoopBlock: public AstNode {
    std::shared_ptr<AstExpression> condition;
    std::vector<std::shared_ptr<AstNode>> statements;
    std::vector<LocalVariableData> localVariables;
    public:
    explicit AstWhileLoopBlock(const TokenLocationInfo &location, std::shared_ptr<AstExpression> condition,std::vector<std::shared_ptr<AstNode>> statements, std::vector<LocalVariableData> localVariables):
    AstNode(location), condition(std::move(condition)),statements(std::move(statements)), localVariables(std::move(localVariables)) {
        if (this->condition->getExpressionType()->getTypeId() == VOID_TYPE_VALUE) {
            throw std::logic_error("while loop conditions may not return a void type. at: "+this->condition->getLocation().toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

class AstDoWhileLoopBlock: public AstNode {
    std::vector<std::shared_ptr<AstNode>> statements;
    std::shared_ptr<AstExpression> condition;
    std::vector<LocalVariableData> localVariables;
    public:
    explicit AstDoWhileLoopBlock(const TokenLocationInfo &location,std::vector<std::shared_ptr<AstNode>> statements,std::shared_ptr<AstExpression> condition,std::vector<LocalVariableData> localVariables):
    AstNode(location), statements(std::move(statements)), condition(std::move(condition)), localVariables(std::move(localVariables)) {
        if (this->condition->getExpressionType()->getTypeId() == VOID_TYPE_VALUE) {
            throw std::logic_error("while loop conditions may not return a void type. at: "+this->condition->getLocation().toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};

class AstForLoopBlock: public AstNode {
    std::shared_ptr<AstNode> initializer;
    std::shared_ptr<AstExpression> condition;
    std::shared_ptr<AstNode> increment;
    std::vector<std::shared_ptr<AstNode>> statements;
    std::vector<LocalVariableData> localVariables;
    public:
    explicit AstForLoopBlock(const TokenLocationInfo &location, std::shared_ptr<AstNode> initializer, std::shared_ptr<AstExpression> condition, std::shared_ptr<AstNode> increment, std::vector<std::shared_ptr<AstNode>> statements,std::vector<LocalVariableData> localVariables):
        AstNode(location), initializer(std::move(initializer)), condition(std::move(condition)), increment(std::move(increment)), statements(std::move(statements)), localVariables(std::move(localVariables)) {
        if (this->condition->getExpressionType()->getTypeId() == VOID_TYPE_VALUE) {
            throw std::logic_error("For loop conditions may not return a void type. at: "+this->condition->getLocation().toString());
        }
    }

    std::vector<std::shared_ptr<AstNode>> getNodes() override;
    std::string toString() override;
    std::shared_ptr<AstNode> deepCopy() override;
};