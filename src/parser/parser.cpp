#include "genos/parser/parser.hpp"
#include "genos/utils/text.hpp"

#include <algorithm>
#include <optional>

namespace genos::parser {

    namespace {

        std::string unquote(std::string_view s) {
            s = trim(s);
            if (s.size() > 1 && s.front() == s.back() && (s.front() == '"' || s.front() == '\'')) {
                s = s.substr(1, s.size() - 2);
            }
            return std::string(s);
        }

        bool read_key_value(std::string_view line, std::string &key, std::string &value) {
            if (line.empty() || !is_alpha(line[0])) return false;

            std::size_t i = 1;
            while (i < line.size() && is_ident_char(line[i])) i++;
            if (i >= line.size() || line[i] != ':') return false;
            if (i + 1 < line.size() && !is_space(line[i + 1])) return false;

            key = std::string(line.substr(0, i));
            value = std::string(trim(line.substr(i + 1)));
            return true;
        }

        Options parse_args(std::string_view text) {
            Options opts;
            std::size_t i = 0;

            while (i < text.size()) {
                while (i < text.size() && is_space(text[i])) i++;
                if (i >= text.size()) break;

                if (text[i] == '"') {
                    std::size_t start = ++i;
                    while (i < text.size() && text[i] != '"') i++;
                    opts.positional.emplace_back(text.substr(start, i - start));
                    if (i < text.size()) i++;
                    continue;
                }

                std::size_t start = i;
                while (i < text.size() && !is_space(text[i]) && text[i] != '=') i++;

                if (i < text.size() && text[i] == '=' && i > start) {
                    std::string key(text.substr(start, i - start));
                    i++;
                    std::string val;
                    if (i < text.size() && text[i] == '"') {
                        std::size_t vstart = ++i;
                        while (i < text.size() && text[i] != '"') i++;
                        val = std::string(text.substr(vstart, i - vstart));
                        if (i < text.size()) i++;
                    } else {
                        std::size_t vstart = i;
                        while (i < text.size() && !is_space(text[i])) i++;
                        val = std::string(text.substr(vstart, i - vstart));
                    }
                    opts.named.emplace_back(std::move(key), std::move(val));
                } else {
                    while (i < text.size() && !is_space(text[i])) i++;
                    opts.positional.emplace_back(text.substr(start, i - start));
                }
            }

            return opts;
        }

        void parse_part_head(std::string_view rest, std::string &title, Options &opts) {
            std::string_view t = trim(rest);
            if (!t.empty() && t.front() == '"') {
                std::size_t close = t.find('"', 1);
                if (close != std::string_view::npos) {
                    title = std::string(t.substr(1, close - 1));
                    std::string_view tail = trim(t.substr(close + 1));
                    if (!tail.empty()) opts = parse_args(tail);
                    return;
                }
            }
            title = std::string(t);
        }

        std::vector<Line> dedent(std::vector<Line> lines) {
            std::size_t margin = std::string::npos;

            for (const Line &l : lines) {
                if (trim(l.text).empty()) continue;
                std::size_t spaces = 0;
                while (spaces < l.text.size() && l.text[spaces] == ' ') spaces++;
                margin = std::min(margin, spaces);
            }

            if (margin == 0 || margin == std::string::npos) return lines;

            for (Line &l : lines) {
                if (l.text.size() >= margin) {
                    l.text.erase(0, margin);
                } else {
                    l.text.clear();
                }
            }
            return lines;
        }

    }  // namespace

    Parser::Parser(const std::vector<lexer::Token> &token_stream) : tokens(token_stream) {}

    const lexer::Token &Parser::peek() const { return tokens[pos]; }

    bool Parser::at_end() const {
        return pos >= tokens.size() || peek().kind == lexer::TokenKind::END_OF_FILE;
    }

    bool Parser::check(lexer::TokenKind kind) const { return !at_end() && peek().kind == kind; }

    bool Parser::check_directive(std::string_view name) const {
        return check(lexer::TokenKind::DIRECTIVE) && peek().name == name;
    }

    const lexer::Token &Parser::consume() { return tokens[pos++]; }

    void Parser::skip_trivia() {
        while (check(lexer::TokenKind::COMMENT) || check(lexer::TokenKind::BLANK)) consume();
    }

    void Parser::report_error(int line, std::string message) {
        errors.push_back({line, std::move(message)});
    }

    Deck Parser::parse() {
        Deck deck;

        if (check(lexer::TokenKind::FRONT_DELIM)) parse_front_matter(deck);

        std::string section;
        int section_line = 0;

        while (!at_end()) {
            skip_trivia();
            if (at_end()) break;

            if (check_directive("section")) {
                const lexer::Token &tok = consume();
                section = tok.value;
                section_line = tok.line;
            } else if (check_directive("slide")) {
                deck.slides.push_back(parse_slide(section, section_line));
            } else {
                const lexer::Token &tok = consume();
                report_error(tok.line, "content outside any @slide");
            }
        }

        deck.errors = std::move(errors);
        return deck;
    }

    void Parser::parse_front_matter(Deck &deck) {
        const lexer::Token &open = consume();
        std::optional<std::size_t> current;

        while (!at_end() && !check(lexer::TokenKind::FRONT_DELIM)) {
            const lexer::Token &tok = consume();
            std::string_view text = tok.raw;
            std::string_view body = trim(text);
            if (body.empty() || body.front() == '#') continue;

            bool indented = is_space(text.front());
            std::string key;
            std::string value;

            if (!indented && read_key_value(text, key, value)) {
                FrontMatterEntry entry;
                entry.line = tok.line;
                entry.key = std::move(key);
                if (!value.empty()) {
                    entry.kind = FrontValueKind::SCALAR;
                    entry.scalar = unquote(value);
                }
                deck.front_matter.push_back(std::move(entry));
                current = deck.front_matter.size() - 1;
                continue;
            }

            FrontMatterEntry *slot = current ? &deck.front_matter[*current] : nullptr;
            if (indented && slot && body.starts_with("- ") &&
                (slot->kind == FrontValueKind::EMPTY || slot->kind == FrontValueKind::LIST)) {
                slot->kind = FrontValueKind::LIST;
                slot->list.push_back(unquote(body.substr(2)));
            } else if (indented && slot && read_key_value(body, key, value) && !value.empty() &&
                       (slot->kind == FrontValueKind::EMPTY || slot->kind == FrontValueKind::MAP)) {
                slot->kind = FrontValueKind::MAP;
                slot->map.emplace_back(std::move(key), unquote(value));
            } else {
                report_error(tok.line, "invalid front matter entry");
            }
        }

        if (!check(lexer::TokenKind::FRONT_DELIM)) {
            report_error(open.line, "front matter is never closed with ---");
            return;
        }

        consume();
        deck.has_front_matter = true;
    }

    Slide Parser::parse_slide(const std::string &section, int section_line) {
        const lexer::Token &open = consume();

        Slide slide;
        slide.line = open.line;
        slide.section = section;
        slide.section_line = section_line;
        slide.title = open.value;

        while (!at_end()) {
            skip_trivia();
            if (at_end() || check_directive("section") || check_directive("slide")) break;
            slide.nodes.push_back(parse_block());
        }

        return slide;
    }

    Node Parser::parse_block() {
        switch (peek().kind) {
        case lexer::TokenKind::FENCE_OPEN: return parse_code_block();
        case lexer::TokenKind::DIRECTIVE:  return parse_directive();
        case lexer::TokenKind::HEADING:    return parse_heading();
        case lexer::TokenKind::MATH_DELIM: return parse_math_block();
        case lexer::TokenKind::TABLE_ROW:  return parse_table();
        case lexer::TokenKind::QUOTE:      return parse_quote();
        case lexer::TokenKind::LIST_ITEM:  return parse_list();
        case lexer::TokenKind::IMAGE:      return parse_image();
        default:                           return parse_paragraph();
        }
    }

    Node Parser::parse_code_block() {
        const lexer::Token &open = consume();

        Node node;
        node.kind = NodeKind::CODE;
        node.line = open.line;

        std::string_view info = trim(open.value);
        if (!info.empty()) {
            Options opts = parse_args(info);
            if (!opts.positional.empty()) {
                node.name = opts.positional.front();
                opts.positional.erase(opts.positional.begin());
            }
            node.options = std::move(opts);
        }

        while (!at_end() && !check(lexer::TokenKind::FENCE_CLOSE)) {
            const lexer::Token &t = consume();
            node.body.push_back({t.line, t.raw});
        }

        if (check(lexer::TokenKind::FENCE_CLOSE)) {
            consume();
        } else {
            report_error(open.line, "code block is never closed");
        }

        node.body = dedent(std::move(node.body));
        return node;
    }

    Node Parser::parse_directive() {
        const lexer::Token &open = consume();

        if (open.name == "end") {
            report_error(open.line, "@end with no matching block open");
            return Node{NodeKind::PARAGRAPH, open.line, 0, {}, {}, {}, {}};
        }

        if (open.name == "trace") {
            Node node;
            node.kind = NodeKind::TRACE;
            node.line = open.line;
            node.name = "trace";
            node.options = parse_args(open.value);
            return node;
        }

        if (open.name == "item" || open.name == "panel") return parse_part(open);

        return parse_container(open);
    }

    Node Parser::parse_container(const lexer::Token &open) {
        Node node;
        node.kind = NodeKind::CONTAINER;
        node.line = open.line;
        node.name = open.name;
        node.options = parse_args(open.value);

        if (open.name == "matrices" || open.name == "diagram") {
            while (!at_end() && !check_directive("end")) {
                if (open.name == "diagram" &&
                    (check_directive("trace") || check_directive("panel"))) {
                    break;
                }
                const lexer::Token &t = consume();
                if (t.kind != lexer::TokenKind::COMMENT) node.body.push_back({t.line, t.raw});
            }
            node.body = dedent(std::move(node.body));
        }

        while (!at_end()) {
            skip_trivia();
            if (at_end()) break;

            if (check_directive("end")) {
                const lexer::Token &close = consume();
                if (!close.value.empty() && close.value != open.name) {
                    report_error(close.line,
                                 "@end " + close.value + " does not match open @" + open.name);
                }
                return node;
            }

            node.children.push_back(parse_block());
        }

        report_error(open.line, "@" + open.name + " is never closed with @end");
        return node;
    }

    Node Parser::parse_part(const lexer::Token &open) {
        Node node;
        node.kind = NodeKind::PART;
        node.line = open.line;
        node.level = open.name == "panel" ? 1 : 0;
        parse_part_head(open.value, node.name, node.options);

        while (!at_end()) {
            skip_trivia();
            if (at_end() || check_directive("end") || check_directive("item") ||
                check_directive("panel") || check_directive("trace") ||
                check_directive("section") || check_directive("slide")) {
                break;
            }
            node.children.push_back(parse_block());
        }

        return node;
    }

    Node Parser::parse_heading() {
        const lexer::Token &tok = consume();

        Node node;
        node.kind = NodeKind::HEADING;
        node.line = tok.line;
        node.level = tok.level;
        node.name = tok.value;
        return node;
    }

    Node Parser::parse_math_block() {
        const lexer::Token &open = consume();
        std::string text(trim(open.raw).substr(2));
        std::string body;

        while (!trim_right(text).ends_with("$$")) {
            body += text + "\n";
            if (at_end()) {
                report_error(open.line, "$$ is never closed");
                break;
            }
            text = consume().raw;
        }

        std::string_view last = trim_right(text);
        if (last.ends_with("$$")) body += last.substr(0, last.size() - 2);

        Node node;
        node.kind = NodeKind::MATH;
        node.line = open.line;
        node.body.push_back({open.line, std::string(trim(body))});
        return node;
    }

    Node Parser::parse_table() {
        Node node;
        node.kind = NodeKind::TABLE;
        node.line = peek().line;

        while (check(lexer::TokenKind::TABLE_ROW)) {
            const lexer::Token &t = consume();
            node.body.push_back({t.line, t.raw});
        }

        node.body = dedent(std::move(node.body));
        return node;
    }

    Node Parser::parse_quote() {
        Node node;
        node.kind = NodeKind::QUOTE;
        node.line = peek().line;

        while (check(lexer::TokenKind::QUOTE)) {
            const lexer::Token &t = consume();
            node.body.push_back({t.line, t.raw});
        }

        node.body = dedent(std::move(node.body));
        return node;
    }

    Node Parser::parse_list() {
        Node node;
        node.kind = NodeKind::LIST;
        node.line = peek().line;

        while (!at_end()) {
            if (check(lexer::TokenKind::LIST_ITEM)) {
                const lexer::Token &t = consume();
                node.body.push_back({t.line, t.raw});
            } else if (check(lexer::TokenKind::TEXT) && !peek().raw.empty() &&
                       peek().raw[0] == ' ') {
                const lexer::Token &t = consume();
                node.body.push_back({t.line, t.raw});
            } else {
                break;
            }
        }

        node.body = dedent(std::move(node.body));
        return node;
    }

    Node Parser::parse_image() {
        const lexer::Token &tok = consume();

        Node node;
        node.kind = NodeKind::IMAGE;
        node.line = tok.line;
        node.body.push_back({tok.line, std::string(trim(tok.raw))});
        return node;
    }

    Node Parser::parse_paragraph() {
        Node node;
        node.kind = NodeKind::PARAGRAPH;
        node.line = peek().line;

        while (check(lexer::TokenKind::TEXT)) {
            const lexer::Token &t = consume();
            node.body.push_back({t.line, std::string(trim(t.raw))});
        }

        if (node.body.empty() && !at_end()) {
            const lexer::Token &t = consume();
            node.body.push_back({t.line, t.raw});
        }

        return node;
    }

}  // namespace genos::parser
