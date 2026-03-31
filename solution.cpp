#include "expression.h"
#include "token.h"
#include "varstate.h"
#include <stdexcept>
#include <limits>

int NumberExpr::evaluate(VarState& vars) {
    return value;
}

int VariableExpr::evaluate(VarState& vars) {
    return vars.get(name);
}

int BinaryOpExpr::evaluate(VarState& vars) {
    int lval = left->evaluate(vars);
    int rval = right->evaluate(vars);

    switch (op) {
        case '+': return lval + rval;
        case '-': return lval - rval;
        case '*': return lval * rval;
        case '/':
            if (rval == 0) {
                throw std::runtime_error("DIVIDE BY ZERO");
            }
            return lval / rval;
        default:
            throw std::runtime_error("SYNTAX ERROR");
    }
}

std::unique_ptr<Expression> ExpressionParser::parse(const std::vector<Token>& tokens, size_t& pos) {
    return parseExpression(tokens, pos);
}

std::unique_ptr<Expression> ExpressionParser::parseExpression(const std::vector<Token>& tokens, size_t& pos) {
    auto left = parseTerm(tokens, pos);

    while (pos < tokens.size() && tokens[pos].type == TokenType::OPERATOR &&
           (tokens[pos].value == "+" || tokens[pos].value == "-")) {
        char op = tokens[pos].value[0];
        pos++;
        auto right = parseTerm(tokens, pos);
        left = std::make_unique<BinaryOpExpr>(std::move(left), std::move(right), op);
    }

    return left;
}

std::unique_ptr<Expression> ExpressionParser::parseTerm(const std::vector<Token>& tokens, size_t& pos) {
    auto left = parseFactor(tokens, pos);

    while (pos < tokens.size() && tokens[pos].type == TokenType::OPERATOR &&
           (tokens[pos].value == "*" || tokens[pos].value == "/")) {
        char op = tokens[pos].value[0];
        pos++;
        auto right = parseFactor(tokens, pos);
        left = std::make_unique<BinaryOpExpr>(std::move(left), std::move(right), op);
    }

    return left;
}

std::unique_ptr<Expression> ExpressionParser::parseFactor(const std::vector<Token>& tokens, size_t& pos) {
    if (pos >= tokens.size()) {
        throw std::runtime_error("SYNTAX ERROR");
    }

    // Handle parentheses
    if (tokens[pos].type == TokenType::LPAREN) {
        pos++; // consume '('
        auto expr = parseExpression(tokens, pos);
        if (pos >= tokens.size() || tokens[pos].type != TokenType::RPAREN) {
            throw std::runtime_error("MISMATCHED PARENTHESIS");
        }
        pos++; // consume ')'
        return expr;
    }

    // Handle negative numbers
    if (tokens[pos].type == TokenType::OPERATOR && tokens[pos].value == "-") {
        pos++;
        auto expr = parseFactor(tokens, pos);
        auto zero = std::make_unique<NumberExpr>(0);
        return std::make_unique<BinaryOpExpr>(std::move(zero), std::move(expr), '-');
    }

    // Handle numbers
    if (tokens[pos].type == TokenType::NUMBER) {
        std::string numStr = tokens[pos].value;
        pos++;

        // Check for integer overflow
        try {
            long long val = std::stoll(numStr);
            if (val > std::numeric_limits<int>::max() || val < std::numeric_limits<int>::min()) {
                throw std::runtime_error("INT LITERAL OVERFLOW");
            }
            return std::make_unique<NumberExpr>(static_cast<int>(val));
        } catch (const std::out_of_range&) {
            throw std::runtime_error("INT LITERAL OVERFLOW");
        }
    }

    // Handle variables
    if (tokens[pos].type == TokenType::IDENTIFIER) {
        std::string name = tokens[pos].value;
        pos++;
        return std::make_unique<VariableExpr>(name);
    }

    throw std::runtime_error("SYNTAX ERROR");
}
