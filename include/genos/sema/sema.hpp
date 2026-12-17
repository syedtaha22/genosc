/**
 * @file sema.hpp
 * @brief Semantic analyzer validating a parsed Deck AST.
 */

#pragma once

#include <string>
#include <vector>

#include "genos/parser/ast.hpp"
#include "genos/utils/diagnostics.hpp"

namespace genos::sema {

    /**
     * @brief Validates front matter keys, slide structure, directive names, and nesting rules.
     */
    class Analyzer {
    public:
        /**
         * @brief Creates a semantic analyzer over a parsed Deck AST.
         *
         * @param deck Parsed deck to validate. The caller must keep it alive for the lifetime of
         *        the analyzer.
         */
        explicit Analyzer(const parser::Deck &deck);

        /**
         * @brief Runs all semantic checks on the deck.
         *
         * @return Collected semantic diagnostics in source order.
         */
        std::vector<Diagnostic> analyze();

    private:
        const parser::Deck &deck;          ///< deck AST being validated
        std::vector<Diagnostic> findings;  ///< diagnostics collected during analysis

        /**
         * @brief Records a semantic error at a source line.
         *
         * @param line 1-based line number.
         * @param message Error description.
         */
        void error(int line, std::string message);

        /**
         * @brief Validates front matter keys, duplicates, value shapes, and required title.
         */
        void check_front_matter();

        /**
         * @brief Validates a single slide's title, lead paragraph, and top-level blocks.
         *
         * @param slide Slide AST to validate.
         */
        void check_slide(const parser::Slide &slide);

        /**
         * @brief Checks whether a container node consumes keyboard arrow navigation.
         *
         * @param node AST node to inspect.
         * @return True for `@tabs`, `@steps`, or `@diagram` with `@panel`/`@trace`.
         */
        bool is_navigable(const parser::Node &node) const;

        /**
         * @brief Validates a block at slide top-level or inside `@detail`.
         *
         * @param node Block node to validate.
         * @param in_detail True when validating children of `@detail`.
         * @param navigable Collects labels of keyboard-navigable blocks on the slide.
         */
        void check_top_level(const parser::Node &node, bool in_detail,
                             std::vector<std::string> &navigable);

        /**
         * @brief Validates blocks inside prose flow (`@item`, `@panel`, callouts, `@quote`,
         *        `@notes`).
         *
         * @param nodes Child nodes to validate.
         */
        void check_flow(const std::vector<parser::Node> &nodes);

        /**
         * @brief Validates a container directive against the directive schema and recurses into its
         *        children.
         *
         * @param node Container node to validate.
         * @param in_flow True when nested inside prose flow.
         */
        void check_container(const parser::Node &node, bool in_flow);
    };

}  // namespace genos::sema
