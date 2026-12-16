/**
 * @file text.hpp
 * @brief Shared ASCII character classification and string-trimming helpers.
 */

#pragma once

#include <string_view>

namespace genos {

    /**
     * @brief Tests whether an ASCII byte is whitespace (`' '`, `'\t'`, `'\r'`, `'\n'`).
     *
     * @param c Character byte to test.
     * @return True if @p c is ASCII whitespace.
     */
    inline bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

    /**
     * @brief Tests whether an ASCII byte is a decimal digit (`0`-`9`).
     *
     * @param c Character byte to test.
     * @return True if @p c is an ASCII digit.
     */
    inline bool is_digit(char c) { return c >= '0' && c <= '9'; }

    /**
     * @brief Tests whether an ASCII byte is an alphabetic letter (`A`-`Z`, `a`-`z`).
     *
     * @param c Character byte to test.
     * @return True if @p c is an ASCII letter.
     */
    inline bool is_alpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

    /**
     * @brief Tests whether an ASCII byte can appear inside an identifier (`A`-`Z`, `a`-`z`, `0`-`9`,
     *        `_`, `-`).
     *
     * @param c Character byte to test.
     * @return True if @p c is an identifier character.
     */
    inline bool is_ident_char(char c) { return is_alpha(c) || is_digit(c) || c == '_' || c == '-'; }

    /**
     * @brief Strips leading ASCII whitespace from a string view.
     *
     * @param s Input view.
     * @return View with leading whitespace removed.
     */
    inline std::string_view trim_left(std::string_view s) {
        while (!s.empty() && is_space(s.front())) s.remove_prefix(1);
        return s;
    }

    /**
     * @brief Strips trailing ASCII whitespace from a string view.
     *
     * @param s Input view.
     * @return View with trailing whitespace removed.
     */
    inline std::string_view trim_right(std::string_view s) {
        while (!s.empty() && is_space(s.back())) s.remove_suffix(1);
        return s;
    }

    /**
     * @brief Strips leading and trailing ASCII whitespace from a string view.
     *
     * @param s Input view.
     * @return View with surrounding whitespace removed.
     */
    inline std::string_view trim(std::string_view s) { return trim_right(trim_left(s)); }

}  // namespace genos
