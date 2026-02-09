#include "shelly/ast/lexer/Lexer.hpp"

namespace shelly::ast
{

Lexer::Lexer(std::string input) : input(std::move(input)) {}

std::optional<Token> Lexer::consume() {
    std::optional<Token> token = peek();
    currentToken = std::nullopt;

    return token;
}

std::optional<Token> Lexer::peek() {
    if (!currentToken.has_value()) {
        loadNextToken();
    }
    return currentToken;
}

bool Lexer::hasTokensLeft() {
    skipWhitespace();
    return !endOfInputReached();
}

void Lexer::loadNextToken() {
    assert(!currentToken.has_value() && "Current token is already loaded, it should be nullopt - loadNextToken");

    if (!hasTokensLeft()) {
        return;
    }
    
    /// @note This lexer is intended for single-line command input, so all tokens  
    ///       are reported as being on line 1 by design. If multi-line input is ever  
    ///       supported, line tracking should be added and used here instead of the  
    ///       hard-coded line number.
    Location tokenLocation = Location(1, charPointer + 1);

    OperationResult tokenLexingResult = OperationResult::Success;

    char currChar = getChar();
    switch (currChar) {
        case '|': {
            advanceChar();
            currentToken = Token(TokenKind::PIPE, tokenLocation);
            break;
        }
        case '>': {
            advanceChar();
            currentToken = Token(TokenKind::OUTPUT_REDIRECTION, tokenLocation);
            break;
        }
        case '<': {
            advanceChar();
            currentToken = Token(TokenKind::INPUT_REDIRECTION, tokenLocation);
            break;
        }
        case '2': {
            advanceChar();
            if (!endOfInputReached() && getChar() == '>') {
                advanceChar();
                currentToken = Token(TokenKind::ERROR_REDIRECTION, tokenLocation);
                break;
            }
            revertAdvanceChar();
        }
        [[fallthrough]];
        default: {
            std::pair<Lexer::OperationResult, Token> result = loadStringLiteral(tokenLocation);
            tokenLexingResult = result.first;
            currentToken = result.second;
            break;
        }
    }

    if (tokenLexingResult != OperationResult::Success) {
        currentToken = Token(TokenKind::UNKNOWN, tokenLocation);
    }
}

void Lexer::advanceChar() {
    assert(charPointer != input.size() && "Char pointer is at the input's end - advanceChar");
    charPointer++;
}

char Lexer::getChar() {
    assert(charPointer != input.size() && "Char pointer is at the input's end - getChar");
    return input[charPointer];
}

void Lexer::revertAdvanceChar() {
    assert(charPointer != 0 && "Cannot revert advancing of char because char pointer points at the input start - revertAdvanceChar");
    charPointer--;
}

bool Lexer::endOfInputReached() {
    return charPointer >= input.size();
}

void Lexer::skipWhitespace() {
    while (!endOfInputReached() && whitespace.contains(getChar())) {
        advanceChar();
    }
}

std::pair<Lexer::OperationResult, Token> Lexer::loadStringLiteral(Location tokenLocation) {
    std::string tokenData;

    while (!endOfInputReached()) {
        char c = getChar();
        if (whitespace.contains(c) || c == '|' || c == '>' || c == '<') {
            break;
        }
        /// @remark Potential performance issue, string is appended char by char and reallocated after each append
        tokenData += c;
        advanceChar();
    }

    return { OperationResult::Success, Token(TokenKind::STRING_LITERAL, tokenLocation, tokenData) };
}

} // namespace shelly::ast