#include "genos/lexer/scanner.hpp"

namespace genos::lexer {

    namespace {

        bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

        bool is_digit(char c) { return c >= '0' && c <= '9'; }

        bool is_alpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

        bool is_ident_char(char c) { return is_alpha(c) || is_digit(c) || c == '_' || c == '-'; }

        std::string_view trim_left(std::string_view s) {
            while (!s.empty() && is_space(s.front())) s.remove_prefix(1);
            return s;
        }

        std::string_view trim_right(std::string_view s) {
            while (!s.empty() && is_space(s.back())) s.remove_suffix(1);
            return s;
        }

        std::string_view trim(std::string_view s) { return trim_right(trim_left(s)); }

        bool read_directive(std::string_view line, std::string &name, std::string &value) {
            std::string_view t = trim_left(line);
            if (t.size() < 2 || t[0] != '@' || !is_alpha(t[1])) return false;

            std::size_t end = 2;
            while (end < t.size() && is_ident_char(t[end])) end++;
            if (end < t.size() && !is_space(t[end])) return false;

            name = std::string(t.substr(1, end - 1));
            value = std::string(trim(t.substr(end)));
            return true;
        }

        std::size_t heading_level(std::string_view line) {
            std::string_view t = trim_left(line);

            std::size_t n = 0;
            while (n < t.size() && t[n] == '#') n++;

            if (n >= 1 && n <= 4 && n < t.size() && t[n] == ' ') return n;
            return 0;
        }

        bool is_list_marker(std::string_view t) {
            if (t.starts_with("- ") || t.starts_with("* ")) return true;

            std::size_t i = 0;
            while (i < t.size() && is_digit(t[i])) i++;

            return i > 0 && t.substr(i, 2) == ". ";
        }

    }  // namespace

    Scanner::Scanner(std::string_view text) : src(text) {
        if (src.starts_with("\xEF\xBB\xBF")) pos = 3;
    }

    std::string Scanner::read_line() {
        std::size_t nl = src.find_first_of("\r\n", pos);
        std::string_view slice =
            nl == std::string_view::npos ? src.substr(pos) : src.substr(pos, nl - pos);

        if (nl == std::string_view::npos) {
            pos = src.size();
        } else {
            std::size_t step = (src[nl] == '\r' && nl + 1 < src.size() && src[nl + 1] == '\n') ? 2 : 1;
            pos = nl + step;
        }

        std::string out;
        for (char c : trim_right(slice)) {
            auto b = static_cast<unsigned char>(c);
            if (c == '\t') {
                out.append(4 - out.size() % 4, ' ');
            } else if (b >= 0x20 && b != 0x7F) {
                out += c;
            }
        }
        return out;
    }

    void Scanner::classify_normal(std::string_view raw, Token &tok) const {
        std::string_view trimmed = trim(raw);
        std::string_view left = trim_left(raw);

        if (trimmed.empty()) {
            tok.kind = TokenKind::BLANK;
        } else if (read_directive(raw, tok.name, tok.value)) {
            tok.kind = TokenKind::DIRECTIVE;
        } else if (trimmed.starts_with("$$")) {
            tok.kind = TokenKind::MATH_DELIM;
        } else if (std::size_t h = heading_level(raw); h != 0) {
            tok.kind = TokenKind::HEADING;
            tok.level = static_cast<int>(h);
            tok.value = std::string(trim(left.substr(h + 1)));
        } else if (left.starts_with("|")) {
            tok.kind = TokenKind::TABLE_ROW;
        } else if (left.starts_with(">")) {
            tok.kind = TokenKind::QUOTE;
        } else if (is_list_marker(left)) {
            tok.kind = TokenKind::LIST_ITEM;
        } else if (left.starts_with("![")) {
            tok.kind = TokenKind::IMAGE;
        } else {
            tok.kind = TokenKind::TEXT;
        }
    }

    Token Scanner::next() {
        if (pos >= src.size()) return Token{TokenKind::END_OF_FILE, line, 0, {}, {}, {}};

        Token tok;
        tok.line = line++;
        tok.raw = read_line();

        const LineClass cls = line_class_of(tok.raw, state, active_fence);
        const Action action = action_of(state, cls);
        state = next_state(state, cls);

        switch (action) {
        case Action::FRONT_DELIM: tok.kind = TokenKind::FRONT_DELIM; break;
        case Action::FRONT_BODY:
            tok.kind = trim(tok.raw).empty() ? TokenKind::BLANK : TokenKind::TEXT;
            break;
        case Action::FENCE_OPEN: {
            Fence fence;
            read_fence(tok.raw, fence);
            tok.kind = TokenKind::FENCE_OPEN;
            tok.name = std::string(fence.mark);
            tok.value = std::string(fence.info);
            active_fence = tok.name;
            break;
        }
        case Action::FENCE_CLOSE:
            tok.kind = TokenKind::FENCE_CLOSE;
            tok.name = active_fence;
            active_fence.clear();
            break;
        case Action::COMMENT:  tok.kind = TokenKind::COMMENT; break;
        case Action::TEXT:     tok.kind = TokenKind::TEXT; break;
        case Action::CLASSIFY: classify_normal(tok.raw, tok); break;
        }

        return tok;
    }

    std::vector<Token> Scanner::tokenize() {
        std::vector<Token> tokens;
        for (;;) {
            tokens.push_back(next());
            if (tokens.back().kind == TokenKind::END_OF_FILE) return tokens;
        }
    }

}  // namespace genos::lexer
