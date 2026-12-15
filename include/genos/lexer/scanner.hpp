/**
 * @file scanner.hpp
 * @brief Line-level scanner for Genos Markdown (.gmd) source text.
 */

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "genos/lexer/dfa.hpp"
#include "genos/lexer/token.hpp"


namespace genos::lexer {

    /**
     * @brief Splits Genos Markdown (.gmd) source text into line-level tokens.
     * 
     * The scanner normalizes each line, classifies it for the modal DFA, transitions state,
     * and emits one token per line followed by TokenKind::END_OF_FILE.
     */
    class Scanner {
    private:
        std::string_view src;          ///< the text being scanned
        std::size_t pos = 0;           ///< offset of the next unread byte
        int line = 1;                  ///< 1-based line number of the next unread line
        State state = State::START;    ///< current modal DFA state
        std::string active_fence;      ///< opening fence marker while in State::CODE_FENCE

        /**
         * @brief Consumes and normalizes the next line from the source text.
         *
         * @return Normalized line text with trailing whitespace removed and tabs expanded.
         */
        std::string read_line();

        /**
         * @brief Classifies a line in State::NORMAL into its specific token kind and fields.
         *
         * @param raw Normalized line text.
         * @param tok Token to populate.
         */
        void classify_normal(std::string_view raw, Token &tok) const;
    
    public:

        /**
         * @brief Creates a scanner over a source text.
         *
         * @param text The text to scan. The caller must keep it alive for the lifetime of the
         *        scanner.
         */
        explicit Scanner(std::string_view text);

        /**
         * @brief Scans the next line-level token.
         *
         * Once the input is exhausted every call returns a TokenKind::END_OF_FILE token.
         *
         * @return The next token.
         */
        Token next();

        /**
         * @brief Scans the rest of the input.
         *
         * @return Every remaining token in order, ending with TokenKind::END_OF_FILE.
         */
        std::vector<Token> tokenize();
    };

} // namespace genos::lexer