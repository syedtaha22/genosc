#include "genos/parser/ast.hpp"

#include <ostream>

namespace genos::parser {

    namespace {

        void print_indent(std::ostream &out, int depth) {
            for (int i = 0; i < depth; i++) out << "  ";
        }

        void print_options(std::ostream &out, const Options &opts) {
            for (const std::string &arg : opts.positional) out << " \"" << arg << '"';
            for (const auto &[k, v] : opts.named) out << ' ' << k << "=\"" << v << '"';
        }

        void print_node(std::ostream &out, const Node &node, int depth) {
            print_indent(out, depth);
            out << node_kind_name(node.kind);

            if (node.kind == NodeKind::HEADING) out << " h" << node.level;
            if (node.kind == NodeKind::PART) out << (node.level == 1 ? " @panel" : " @item");
            if (!node.name.empty()) out << " \"" << node.name << '"';
            print_options(out, node.options);
            out << " (line " << node.line << ")\n";

            if (node.children.empty()) {
                for (const Line &l : node.body) {
                    print_indent(out, depth + 1);
                    out << l.number << ": " << l.text << "\n";
                }
            } else {
                for (const Node &child : node.children) print_node(out, child, depth + 1);
            }
        }

    }  // namespace

    const char *node_kind_name(NodeKind kind) {
        switch (kind) {
        case NodeKind::CODE:      return "CODE";
        case NodeKind::CONTAINER: return "CONTAINER";
        case NodeKind::PART:      return "PART";
        case NodeKind::TRACE:     return "TRACE";
        case NodeKind::HEADING:   return "HEADING";
        case NodeKind::MATH:      return "MATH";
        case NodeKind::TABLE:     return "TABLE";
        case NodeKind::LIST:      return "LIST";
        case NodeKind::QUOTE:     return "QUOTE";
        case NodeKind::IMAGE:     return "IMAGE";
        case NodeKind::PARAGRAPH: return "PARAGRAPH";
        }
        return "UNKNOWN";
    }

    void print_ast(std::ostream &out, const Deck &deck) {
        out << "DECK\n";

        if (deck.has_front_matter) {
            out << "  FRONT_MATTER\n";
            for (const FrontMatterEntry &entry : deck.front_matter) {
                out << "    " << entry.key << ':';
                if (entry.kind == FrontValueKind::SCALAR) {
                    out << ' ' << entry.scalar << "\n";
                } else if (entry.kind == FrontValueKind::LIST) {
                    out << "\n";
                    for (const std::string &item : entry.list) out << "      - " << item << "\n";
                } else if (entry.kind == FrontValueKind::MAP) {
                    out << "\n";
                    for (const auto &[k, v] : entry.map) out << "      " << k << ": " << v << "\n";
                } else {
                    out << "\n";
                }
            }
        }

        for (const Slide &slide : deck.slides) {
            out << "  SLIDE";
            if (!slide.section.empty()) out << " [" << slide.section << "]";
            if (!slide.title.empty()) out << " \"" << slide.title << '"';
            out << " (line " << slide.line << ")\n";

            for (const Node &node : slide.nodes) print_node(out, node, 2);
        }
    }

}  // namespace genos::parser
