/**
 * @file dfa.hpp
 * @brief DFA for line-level tokenization of Genos Markdown (.gmd) source text.
 */

#pragma once

#include <cstddef>
#include <string_view>  

namespace genos::lexer {

    /**
     * @brief The class a normalized line belongs to (Columns of transition table).
     */
    enum class LineClass {
        FRONT_DELIM,     ///< exact "---"
        FENCE_CLOSE,     ///< closes the currently open code fence
        FENCE_OPEN,      ///< opens a ``` or ~~~ code fence
        COMMENT_SINGLE,  ///< column-0 "<!--" closed by "-->" on the same line
        COMMENT_OPEN,    ///< column-0 "<!--" without a closing "-->"
        COMMENT_CLOSE,   ///< contains "-->"
        OTHER            ///< any line not in the classes above
    };

    /**
     * @brief The number of line classes, the column count of the transition table.
     */
    inline constexpr std::size_t kNumLineClasses = static_cast<std::size_t>(LineClass::OTHER) + 1;

    /**
     * @brief State of the line level DFA (Rows of the transition table).
     */
    enum class State {
        START,        ///< before line 1
        FRONT_MATTER, ///< inside a leading --- ... --- header block
        NORMAL,       ///< standard document body
        CODE_FENCE,   ///< inside an open ``` or ~~~ block
        HTML_COMMENT  ///< inside a multi-line column-0 <!-- ... --> comment
    };

    /**
     * @brief The number of states, the row count of the transition table.
     */
    inline constexpr std::size_t kNumStates = static_cast<std::size_t>(State::HTML_COMMENT) + 1;

    /**
     * @brief What the scanner emits on a DFA transition.
     */
    enum class Action {
        FRONT_DELIM,  ///< emit FRONT_DELIM
        FRONT_BODY,   ///< emit BLANK if empty, otherwise TEXT
        FENCE_OPEN,   ///< emit FENCE_OPEN and store active fence marker
        FENCE_CLOSE,  ///< emit FENCE_CLOSE and clear active fence marker
        COMMENT,      ///< emit COMMENT
        TEXT,         ///< emit TEXT verbatim
        CLASSIFY      ///< classify line as a NORMAL-state token
    };

    /**
     * @brief Parsed fence delimiter and optional trailing info string.
     */
    struct Fence {
        std::string_view mark;  ///< repeated ` or ~ run (length >= 3)
        std::string_view info;  ///< left-trimmed text after the fence run
    };

    /**
     * @brief Returns true if a normalized line is a fence delimiter and parses it.
     *
     * @param line Normalized line text.
     * @param fence Parsed fence delimiter and info string.
     * @return True if the line is a fence delimiter, false otherwise.
     */
    bool read_fence(std::string_view line, Fence &fence);

    /**
     * @brief Maps a normalized line to its line class.
     *
     * @param line The normalized line to classify.
     * @param state The current DFA state.
     * @param active_fence The active fence marker when in State::CODE_FENCE, or empty.
     * @return The class of @p line.
     */
    LineClass line_class_of(std::string_view line, State state, std::string_view active_fence);

    /**
     * @brief Looks up the next state of the DFA.
     *
     * @param from The current state.
     * @param on The class of the next line.
     * @return The next state.
     */
    State next_state(State from, LineClass on);

    /**
     * @brief Looks up the scanner action for a DFA transition.
     *
     * @param from The current state.
     * @param on The class of the next line.
     * @return The action to execute for this transition.
     */
    Action action_of(State from, LineClass on);   

} // namespace genos::lexer