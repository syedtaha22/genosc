/**
 * @file parser.hpp
 * @brief Recursive-descent syntax parser for Genos Markdown (.gmd) token streams.
 */

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "genos/lexer/token.hpp"
#include "genos/parser/ast.hpp"

namespace genos::parser {

    /**
     * @brief Recursive-descent syntax parser turning a lexer token stream into a Deck AST.
     *
     * Each private parsing method corresponds to one grammar production and reads directly
     * from the line-level token stream emitted by genos::lexer::Scanner.
     */
    class Parser {
    public:
        /**
         * @brief Creates a parser over a token stream.
         *
         * @param token_stream Token stream ending with TokenKind::END_OF_FILE. The caller must
         *        keep it alive for the lifetime of the parser.
         */
        explicit Parser(const std::vector<lexer::Token> &token_stream);

        /**
         * @brief Parses the full token stream into a Deck AST.
         *
         * @return Parsed Deck containing front matter, slides, and any syntax errors.
         */
        Deck parse();

    private:
        const std::vector<lexer::Token> &tokens;  ///< input token stream
        std::size_t pos = 0;                      ///< index of the next unread token
        std::vector<SyntaxError> errors;          ///< collected syntax errors

        /**
         * @brief Returns the next token without consuming it.
         *
         * @return The next token, or the final END_OF_FILE token once exhausted.
         */
        const lexer::Token &peek() const;

        /**
         * @brief Tells whether the parser has reached TokenKind::END_OF_FILE.
         *
         * @return True at end of input.
         */
        bool at_end() const;

        /**
         * @brief Tells whether the next token has a given kind.
         *
         * @param kind Token kind to test.
         * @return True if the next token has @p kind.
         */
        bool check(lexer::TokenKind kind) const;

        /**
         * @brief Tells whether the next token is a DIRECTIVE with a given name.
         *
         * @param name Directive name without '@'.
         * @return True if the next token is `@<name>`.
         */
        bool check_directive(std::string_view name) const;

        /**
         * @brief Consumes and returns the next token.
         *
         * @return Reference to the consumed token.
         */
        const lexer::Token &consume();

        /**
         * @brief Skips consecutive COMMENT and BLANK tokens.
         */
        void skip_trivia();

        /**
         * @brief Records a syntax error at a source line.
         *
         * @param line 1-based line number.
         * @param message Error message.
         */
        void report_error(int line, std::string message);

        /**
         * @brief Parses `FrontMatter -> FRONT_DELIM FrontLines FRONT_DELIM`.
         *
         * @param deck Deck receiving parsed front matter entries.
         */
        void parse_front_matter(Deck &deck);

        /**
         * @brief Parses `Slide -> DIRECTIVE(slide) Trivia BlockList`.
         *
         * @param section Active section title.
         * @param section_line Active section line number.
         * @return Parsed Slide AST.
         */
        Slide parse_slide(const std::string &section, int section_line);

        /**
         * @brief Parses `Block -> CodeBlock | Container | Part | Trace | Heading | MathBlock |
         *        Table | List | Quote | Image | Paragraph`.
         *
         * @return Parsed block Node.
         */
        Node parse_block();

        /**
         * @brief Parses `CodeBlock -> FENCE_OPEN CodeLines FENCE_CLOSE`.
         *
         * @return Parsed CODE Node.
         */
        Node parse_code_block();

        /**
         * @brief Dispatches `DIRECTIVE(end)`, `DIRECTIVE(trace)`, `DIRECTIVE(item|panel)`, or
         *        container directives.
         *
         * @return Parsed directive Node.
         */
        Node parse_directive();

        /**
         * @brief Parses `Container -> DIRECTIVE(other) Trivia BlockList DIRECTIVE(end) |
         *        DIRECTIVE(matrices) RawLines DIRECTIVE(end) | DIRECTIVE(diagram) DiagramBody
         *        DiagramTail DIRECTIVE(end)`.
         *
         * @param open Opening directive token.
         * @return Parsed CONTAINER Node.
         */
        Node parse_container(const lexer::Token &open);

        /**
         * @brief Parses `Part -> DIRECTIVE(item) Trivia BlockList | DIRECTIVE(panel) Trivia
         *        BlockList`.
         *
         * @param open Opening `@item` or `@panel` token.
         * @return Parsed PART Node.
         */
        Node parse_part(const lexer::Token &open);

        /**
         * @brief Parses `Heading -> HEADING`.
         *
         * @return Parsed HEADING Node.
         */
        Node parse_heading();

        /**
         * @brief Parses `MathBlock -> MATH_DELIM MathTail`.
         *
         * @return Parsed MATH Node.
         */
        Node parse_math_block();

        /**
         * @brief Parses `Table -> TABLE_ROW TableRows`.
         *
         * @return Parsed TABLE Node.
         */
        Node parse_table();

        /**
         * @brief Parses `Quote -> QUOTE QuoteLines`.
         *
         * @return Parsed QUOTE Node.
         */
        Node parse_quote();

        /**
         * @brief Parses `List -> LIST_ITEM ListTail`.
         *
         * @return Parsed LIST Node.
         */
        Node parse_list();

        /**
         * @brief Parses `Image -> IMAGE`.
         *
         * @return Parsed IMAGE Node.
         */
        Node parse_image();

        /**
         * @brief Parses `Paragraph -> TEXT TextLines`.
         *
         * @return Parsed PARAGRAPH Node.
         */
        Node parse_paragraph();
    };

}  // namespace genos::parser
