#include "genos/lexer/token.hpp"

#include <ostream>

namespace genos::lexer {

    const char *token_kind_name(TokenKind kind) {
        switch (kind) {
        case TokenKind::FRONT_DELIM: return "FRONT_DELIM";
        case TokenKind::DIRECTIVE:   return "DIRECTIVE";
        case TokenKind::FENCE_OPEN:  return "FENCE_OPEN";
        case TokenKind::FENCE_CLOSE: return "FENCE_CLOSE";
        case TokenKind::MATH_DELIM:  return "MATH_DELIM";
        case TokenKind::HEADING:     return "HEADING";
        case TokenKind::TABLE_ROW:   return "TABLE_ROW";
        case TokenKind::QUOTE:       return "QUOTE";
        case TokenKind::LIST_ITEM:   return "LIST_ITEM";
        case TokenKind::IMAGE:       return "IMAGE";
        case TokenKind::COMMENT:     return "COMMENT";
        case TokenKind::BLANK:       return "BLANK";
        case TokenKind::TEXT:        return "TEXT";
        case TokenKind::END_OF_FILE: return "END_OF_FILE";
        }
        return "UNKNOWN";
    }

    std::ostream &operator<<(std::ostream &out, const Token &token) {
        out << '<' << token_kind_name(token.kind) << ',';
        if (!token.raw.empty()) out << ' ' << token.raw;
        return out << '>';
    }



} // namespace genos::lexer