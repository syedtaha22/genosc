/**
 * @file ast.hpp
 * @brief AST types produced by the recursive-descent parser.
 */

#pragma once

#include <iosfwd>
#include <string>
#include <utility>
#include <vector>

namespace genos::parser {

    /**
     * @brief A single normalized source line paired with its 1-based line number.
     */
    struct Line {
        int number = 0;    ///< 1-based line number in the input
        std::string text;  ///< normalized line text
    };

    /**
     * @brief A syntax error reported during parsing.
     */
    struct SyntaxError {
        int line = 0;         ///< 1-based line number where the error occurred
        std::string message;  ///< human-readable description of the error
    };

    /**
     * @brief Positional and named arguments parsed from a directive or fence header.
     */
    struct Options {
        std::vector<std::string> positional;                    ///< bare or quoted positional args
        std::vector<std::pair<std::string, std::string>> named; ///< key=value pairs in source order
    };

    /**
     * @brief Value shape of a YAML front matter entry.
     */
    enum class FrontValueKind {
        EMPTY,   ///< key: with no value yet
        SCALAR,  ///< key: value
        LIST,    ///< indented - item list
        MAP      ///< indented subkey: value map
    };

    /**
     * @brief A single entry parsed from YAML front matter.
     */
    struct FrontMatterEntry {
        int line = 0;                                         ///< 1-based line of the key
        std::string key;                                      ///< top-level front matter key
        FrontValueKind kind = FrontValueKind::EMPTY;          ///< shape of the entry value
        std::string scalar;                                   ///< value when kind is SCALAR
        std::vector<std::string> list;                        ///< items when kind is LIST
        std::vector<std::pair<std::string, std::string>> map; ///< entries when kind is MAP
    };

    /**
     * @brief Syntactic kind of a block-level AST node.
     */
    enum class NodeKind {
        CODE,       ///< fenced code block
        CONTAINER,  ///< @name ... @end block
        PART,       ///< @item or @panel child block
        TRACE,      ///< @trace directive
        HEADING,    ///< # to #### heading
        MATH,       ///< $$ ... $$ display math block
        TABLE,      ///< contiguous | table rows
        LIST,       ///< contiguous list items and continuations
        QUOTE,      ///< contiguous > blockquote lines
        IMAGE,      ///< ![alt](src) line
        PARAGRAPH   ///< contiguous prose lines
    };

    /**
     * @brief A recursive block-level AST node.
     */
    struct Node {
        NodeKind kind = NodeKind::PARAGRAPH;  ///< node kind
        int line = 0;                         ///< 1-based starting line
        int level = 0;                        ///< heading depth (1-4), or 0=@item 1=@panel for PART
        std::string name;                     ///< directive name, code language, part title, or heading
        Options options;                      ///< parsed header arguments
        std::vector<Line> body;               ///< raw lines for leaf and raw-body nodes
        std::vector<Node> children;           ///< child nodes for containers and parts
    };

    /**
     * @brief A single slide in the parsed deck.
     */
    struct Slide {
        int line = 0;            ///< 1-based starting line
        std::string section;     ///< active @section title, or empty
        int section_line = 0;    ///< 1-based line of the active @section
        std::string title;       ///< @slide title, or empty
        std::vector<Node> nodes; ///< block AST nodes inside the slide
    };

    /**
     * @brief Root AST for a parsed .gmd presentation deck.
     */
    struct Deck {
        bool has_front_matter = false;               ///< true if a closed --- header was present
        std::vector<FrontMatterEntry> front_matter;  ///< parsed front matter entries
        std::vector<Slide> slides;                   ///< parsed slides in deck order
        std::vector<SyntaxError> errors;             ///< syntax errors collected during parsing
    };

    /**
     * @brief Returns the upper case name of a node kind, for example "CONTAINER".
     *
     * @param kind The node kind.
     * @return A static string naming @p kind.
     */
    const char *node_kind_name(NodeKind kind);

    /**
     * @brief Prints a readable indented tree view of a parsed deck AST.
     *
     * @param out Output stream.
     * @param deck Deck AST to print.
     */
    void print_ast(std::ostream &out, const Deck &deck);

}  // namespace genos::parser
