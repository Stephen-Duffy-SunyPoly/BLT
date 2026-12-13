#pragma once
#include <iostream>
#include <string>

#include "DataTypes.hpp"

struct TokenLocationInfo {
    const std::string fileName;
    const size_t line;
    const size_t column;

    [[nodiscard]] std::string toString() const {
        return fileName +"("+std::to_string(line)+"):" + std::to_string(column);
    }
};

inline std::ostream& operator <<(std::ostream& os, const TokenLocationInfo& info) {
    return os << info.fileName  << "(" << info.line << "):" << info.column;
}

struct FunctionSignature {
    std::shared_ptr<DataType> returnType;
    std::string name;
    std::vector<std::shared_ptr<DataType>> parameters;
};

inline std::ostream& operator <<(std::ostream& os, const FunctionSignature& sig) {
    os << sig.returnType.get() << " " << sig.name << "(";
    for (const auto& parameter : sig.parameters) {
        os << parameter << ", ";
    }
    os << ")";
    return os;
}
