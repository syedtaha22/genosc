#include "genos/sema/sema.hpp"

#include <algorithm>
#include <string_view>

namespace genos::sema {

    namespace {

        enum class FrontType { SCALAR, LIST, SCALAR_OR_MAP };

        struct FrontKeySpec {
            std::string_view key;
            FrontType type;
            const char *expected;
        };

        constexpr FrontKeySpec kFrontKeys[] = {
            {"title",    FrontType::SCALAR,        "a single value"},
            {"subtitle", FrontType::SCALAR,        "a single value"},
            {"summary",  FrontType::SCALAR,        "a single value"},
            {"author",   FrontType::SCALAR,        "a single value"},
            {"date",     FrontType::SCALAR,        "a single value"},
            {"version",  FrontType::SCALAR,        "a single value"},
            {"links",    FrontType::LIST,          "a list"},
            {"logo",     FrontType::SCALAR,        "a single value"},
            {"theme",    FrontType::SCALAR_OR_MAP, "a name, file path, or key-value map"},
            {"closing",  FrontType::SCALAR,        "a single value"},
        };

        const FrontKeySpec *find_front_key(std::string_view key) {
            for (const FrontKeySpec &spec : kFrontKeys) {
                if (spec.key == key) return &spec;
            }
            return nullptr;
        }

        enum class DirectiveRole {
            PARTED,
            DIAGRAM,
            TABULAR,
            MATRICES,
            CALLOUT,
            QUOTE,
            DETAIL,
            NOTES,
        };

        struct DirectiveSpec {
            std::string_view name;
            DirectiveRole role;
            bool allow_in_flow;
            bool always_navigable;
            std::size_t min_items;
        };

        constexpr DirectiveSpec kDirectives[] = {
            {"tabs",     DirectiveRole::PARTED,   false, true,  2},
            {"steps",    DirectiveRole::PARTED,   false, true,  2},
            {"cards",    DirectiveRole::PARTED,   false, false, 2},
            {"columns",  DirectiveRole::PARTED,   false, false, 2},
            {"stats",    DirectiveRole::PARTED,   false, false, 1},
            {"diagram",  DirectiveRole::DIAGRAM,  false, false, 0},
            {"chart",    DirectiveRole::TABULAR,  true,  false, 0},
            {"table",    DirectiveRole::TABULAR,  true,  false, 0},
            {"matrices", DirectiveRole::MATRICES, true,  false, 0},
            {"detail",   DirectiveRole::DETAIL,   true,  false, 0},
            {"note",     DirectiveRole::CALLOUT,  true,  false, 0},
            {"tip",      DirectiveRole::CALLOUT,  true,  false, 0},
            {"warning",  DirectiveRole::CALLOUT,  true,  false, 0},
            {"quote",    DirectiveRole::QUOTE,    true,  false, 0},
            {"notes",    DirectiveRole::NOTES,    false, false, 0},
        };

        const DirectiveSpec *find_directive(std::string_view name) {
            for (const DirectiveSpec &spec : kDirectives) {
                if (spec.name == name) return &spec;
            }
            return nullptr;
        }

        bool matches_front_type(parser::FrontValueKind kind, FrontType expected) {
            switch (expected) {
            case FrontType::SCALAR: return kind == parser::FrontValueKind::SCALAR;
            case FrontType::LIST:   return kind == parser::FrontValueKind::LIST;
            case FrontType::SCALAR_OR_MAP:
                return kind == parser::FrontValueKind::SCALAR ||
                       kind == parser::FrontValueKind::MAP;
            }
            return false;
        }

        std::string join_names(const std::vector<std::string> &items) {
            std::string out;
            for (std::size_t i = 0; i < items.size(); i++) {
                if (i > 0) out += " and ";
                out += items[i];
            }
            return out;
        }

    }  // namespace

    Analyzer::Analyzer(const parser::Deck &deck) : deck(deck) {}

    void Analyzer::error(int line, std::string message) {
        findings.push_back({Severity::ERROR, line, std::move(message)});
    }

    std::vector<Diagnostic> Analyzer::analyze() {
        check_front_matter();

        if (deck.slides.empty()) error(1, "deck needs at least one @slide");

        for (const parser::Slide &slide : deck.slides) check_slide(slide);

        return std::move(findings);
    }

    void Analyzer::check_front_matter() {
        std::vector<std::string_view> seen;
        std::string title;

        for (const parser::FrontMatterEntry &entry : deck.front_matter) {
            const FrontKeySpec *spec = find_front_key(entry.key);
            if (!spec) error(entry.line, "unknown front matter key: " + entry.key);

            if (std::find(seen.begin(), seen.end(), entry.key) != seen.end()) {
                error(entry.line, "duplicate front matter key: " + entry.key);
            } else {
                seen.push_back(entry.key);
            }

            if (!spec || entry.kind == parser::FrontValueKind::EMPTY) continue;

            if (!matches_front_type(entry.kind, spec->type)) {
                error(entry.line, "front matter " + entry.key + " expects " + spec->expected);
                continue;
            }

            if (entry.key == "title") title = entry.scalar;
        }

        if (title.empty()) error(1, "front matter requires a non-empty title:");
    }

    void Analyzer::check_slide(const parser::Slide &slide) {
        if (slide.title.empty()) error(slide.line, "@slide requires a title");

        std::size_t start = 0;
        if (slide.nodes.empty() || slide.nodes.front().kind != parser::NodeKind::PARAGRAPH) {
            error(slide.line, "slide must start with a lead paragraph");
        } else {
            start = 1;
        }

        std::vector<std::string> navigable;
        for (std::size_t i = start; i < slide.nodes.size(); i++) {
            check_top_level(slide.nodes[i], false, navigable);
        }

        if (navigable.size() > 1) {
            error(slide.line,
                  "slide may have at most one navigable block: found " + join_names(navigable));
        }
    }

    bool Analyzer::is_navigable(const parser::Node &node) const {
        if (node.kind != parser::NodeKind::CONTAINER) return false;

        const DirectiveSpec *spec = find_directive(node.name);
        if (!spec) return false;
        if (spec->always_navigable) return true;

        if (spec->role == DirectiveRole::DIAGRAM) {
            for (const parser::Node &child : node.children) {
                if ((child.kind == parser::NodeKind::PART && child.level == 1) ||
                    child.kind == parser::NodeKind::TRACE) {
                    return true;
                }
            }
        }
        return false;
    }

    void Analyzer::check_top_level(const parser::Node &node, bool in_detail,
                                   std::vector<std::string> &navigable) {
        if (node.kind == parser::NodeKind::PART) {
            std::string tag = node.level == 1 ? "@panel" : "@item";
            error(node.line, tag + " belongs inside a layout container or @diagram");
            return;
        }

        if (node.kind == parser::NodeKind::TRACE) {
            error(node.line, "@trace belongs inside @diagram");
            return;
        }

        if (node.kind != parser::NodeKind::CONTAINER) return;

        if (node.name == "detail" && !in_detail) {
            for (const parser::Node &child : node.children) {
                if (is_navigable(child)) {
                    error(child.line, "@detail cannot contain navigable @" + child.name);
                }
                std::vector<std::string> ignored;
                check_top_level(child, true, ignored);
            }
            return;
        }

        check_container(node, false);

        if (!in_detail && is_navigable(node)) {
            navigable.push_back("@" + node.name + " (line " + std::to_string(node.line) + ")");
        }
    }

    void Analyzer::check_flow(const std::vector<parser::Node> &nodes) {
        for (const parser::Node &node : nodes) {
            if (node.kind == parser::NodeKind::PART) {
                std::string tag = node.level == 1 ? "@panel" : "@item";
                error(node.line, tag + " belongs directly inside its parent container");
            } else if (node.kind == parser::NodeKind::TRACE) {
                error(node.line, "@trace belongs inside @diagram");
            } else if (node.kind == parser::NodeKind::CONTAINER) {
                check_container(node, true);
            }
        }
    }

    void Analyzer::check_container(const parser::Node &node, bool in_flow) {
        const DirectiveSpec *spec = find_directive(node.name);
        if (!spec) {
            error(node.line, "unknown directive @" + node.name);
            check_flow(node.children);
            return;
        }

        if (in_flow && !spec->allow_in_flow) {
            if (spec->role == DirectiveRole::NOTES) {
                error(node.line, "@notes belongs directly on a slide");
            } else {
                error(node.line, "@" + node.name + " cannot be nested inside another block");
            }
            return;
        }

        switch (spec->role) {
        case DirectiveRole::PARTED: {
            std::size_t items = 0;
            for (const parser::Node &child : node.children) {
                if (child.kind == parser::NodeKind::PART && child.level == 0) {
                    items++;
                    check_flow(child.children);
                } else {
                    error(child.line, "only @item entries belong inside @" + node.name);
                }
            }
            if (items < spec->min_items) {
                error(node.line,
                      "@" + node.name + " requires at least " + std::to_string(spec->min_items) +
                          " @item entries");
            }
            break;
        }

        case DirectiveRole::DIAGRAM:
            for (const parser::Node &child : node.children) {
                if (child.kind == parser::NodeKind::TRACE) continue;
                if (child.kind == parser::NodeKind::PART && child.level == 1) {
                    check_flow(child.children);
                } else {
                    error(child.line,
                          "only @trace and @panel directives may follow diagram source");
                }
            }
            break;

        case DirectiveRole::TABULAR:
            if (node.children.size() != 1 || node.children.front().kind != parser::NodeKind::TABLE) {
                error(node.line, "@" + node.name + " must contain exactly one table");
            }
            break;

        case DirectiveRole::MATRICES: break;

        case DirectiveRole::CALLOUT:
        case DirectiveRole::QUOTE:
        case DirectiveRole::DETAIL:
        case DirectiveRole::NOTES:   check_flow(node.children); break;
        }
    }

}  // namespace genos::sema
