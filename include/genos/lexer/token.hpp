/**
 * @file token.hpp
 * @brief Line-level tokens emitted by the lexer.
 * 
 */

#pragma once

#include <iosfwd>
#include <string>

namespace genos::lexer {

    enum class TokenKind {
        FRONT_DELIM,   ///< ---
        DIRECTIVE,     ///< @name tail
        FENCE_OPEN,    ///< ```info or ~~~info
        FENCE_CLOSE,   ///< closing ``` or ~~~
        MATH_DELIM,    ///< $$
        HEADING,       ///< # to #### text
        TABLE_ROW,     ///< | ...
        QUOTE,         ///< > ...
        LIST_ITEM,     ///< - , * , or 1.
        IMAGE,         ///< ![...
        COMMENT,       ///< <!-- ... -->
        BLANK,         ///< empty or whitespace-only line
        TEXT,          ///< any other line
        END_OF_FILE    ///< end of input
    };

    /**
     * @brief A line-level lexical token.
     */
    struct Token {
        TokenKind kind = TokenKind::TEXT;   ///< the class of the token
        int line = 0;                       ///< 1-based line number
        int level = 0;                      ///< Heading depth (1-4) for Heading tokens.
        std::string name;                   ///< Directive name or fence marker.
        std::string value;                  ///< Directive tail, fence info, or heading text.
        std::string raw;                    ///< Full normalized line text.
    };

    /**
     * @brief Returns the upper case name of a token kind, for example "FRONT_DELIM".
     * 
     * @param kind the token kind.
     * @return A static string naming @p kind.
     */
    const char *token_kind_name(TokenKind kind);

    /**
     * @brief Writes a token as `<KIND, raw>`, or `<KIND,>` when raw is empty.
     * 
     * @param out Output stream.
     * @param token Token to write.
     * @return Reference to @p out.
     */
    std::ostream &operator<<(std::ostream &out, const Token &token);


} // namespace genos::lexer