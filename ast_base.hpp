#pragma once
#include <utility>
#include <vector>
#include <memory>
#include "DataTypes.hpp"
#include "commonStructures.hpp"

class AstNode {
    TokenLocationInfo location;
public:
    explicit AstNode(TokenLocationInfo location) : location(std::move(location)) {}
    virtual ~AstNode() = default;
    virtual std::vector<std::shared_ptr<AstNode>> getNodes() = 0;
    virtual std::string toString() = 0;
    virtual std::shared_ptr<AstNode> deepCopy() = 0;
    //TODO Convert to IR function
    TokenLocationInfo getLocation();
};

class AstExpression : public AstNode {
    public:
    explicit AstExpression(const TokenLocationInfo &location): AstNode(location) {}

    virtual std::shared_ptr<DataType> getExpressionType() = 0;
    virtual std::shared_ptr<AstExpression> resolve() = 0;
    virtual bool isCompileTimeValue() {
        return false;
    }
    virtual std::shared_ptr<void> getValue() {
        return nullptr;
    }
};

inline std::string astToString(AstNode *node) {
    std::string result = node->toString()+"(";
    for (const auto& subNode : node->getNodes()) {
        result += astToString(subNode.get());
        if (subNode != node->getNodes().back()) {
            result += ", ";
        }
    }
    result += ')';
    return result;
}