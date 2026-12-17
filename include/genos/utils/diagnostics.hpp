/**
 * @file diagnostics.hpp
 * @brief Compiler diagnostic severity and message types.
 */

#pragma once

#include <string>

namespace genos {

    /**
     * @brief Severity level of a compiler diagnostic.
     */
    enum class Severity {
        ERROR,   ///< fatal compile error
        WARNING  ///< non-fatal warning
    };

    /**
     * @brief A single diagnostic tied to a 1-based source line.
     */
    struct Diagnostic {
        Severity severity = Severity::ERROR;  ///< diagnostic severity
        int line = 0;                         ///< 1-based source line number
        std::string message;                  ///< diagnostic text
    };

}  // namespace genos
