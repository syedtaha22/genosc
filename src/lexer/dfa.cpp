#include "genos/lexer/dfa.hpp"

#include <array>
#include <initializer_list>


namespace genos::lexer { 

    namespace {

        struct Transition {
            State next;
            Action action;
        }; 

        using TransitionTable = std::array<std::array<Transition, kNumLineClasses>, kNumStates>;
        
        constexpr std::size_t index(LineClass c) { return static_cast<std::size_t>(c); }
        constexpr std::size_t index(State s) { return static_cast<std::size_t>(s); }

        bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

        std::string_view trim_left(std::string_view s) {
            while (!s.empty() && is_space(s.front())) s.remove_prefix(1);
            return s;
        }

        std::string_view trim_right(std::string_view s) {
            while (!s.empty() && is_space(s.back())) s.remove_suffix(1);
            return s;
        }

        bool has(std::string_view s, std::string_view sub) {
            return s.find(sub) != std::string_view::npos;
        }

        bool closes_fence(std::string_view line, std::string_view mark) {
            Fence fence;
            if (!read_fence(line, fence)) return false;

            return fence.mark[0] == mark[0] && fence.mark.size() >= mark.size() &&
                   trim_right(fence.info).empty();
        }

        constexpr TransitionTable build_transition_table() {
            TransitionTable table{};

            auto fill = [&table](State from, Transition tr) {
                for (Transition &entry : table[index(from)]) entry = tr;
            };

            auto on = [&table](State from, std::initializer_list<LineClass> classes, Transition tr) {
                for (LineClass c : classes) table[index(from)][index(c)] = tr;
            };

            using C = LineClass;
            using S = State;
            using A = Action;

            fill(S::START, {S::NORMAL, A::CLASSIFY});
            on(S::START, {C::FRONT_DELIM}, {S::FRONT_MATTER, A::FRONT_DELIM});
            on(S::START, {C::FENCE_OPEN, C::FENCE_CLOSE}, {S::CODE_FENCE, A::FENCE_OPEN});
            on(S::START, {C::COMMENT_SINGLE}, {S::NORMAL, A::COMMENT});
            on(S::START, {C::COMMENT_OPEN}, {S::HTML_COMMENT, A::COMMENT});

            fill(S::FRONT_MATTER, {S::FRONT_MATTER, A::FRONT_BODY});
            on(S::FRONT_MATTER, {C::FRONT_DELIM}, {S::NORMAL, A::FRONT_DELIM});

            fill(S::NORMAL, {S::NORMAL, A::CLASSIFY});
            on(S::NORMAL, {C::FENCE_OPEN, C::FENCE_CLOSE}, {S::CODE_FENCE, A::FENCE_OPEN});
            on(S::NORMAL, {C::COMMENT_SINGLE}, {S::NORMAL, A::COMMENT});
            on(S::NORMAL, {C::COMMENT_OPEN}, {S::HTML_COMMENT, A::COMMENT});

            fill(S::CODE_FENCE, {S::CODE_FENCE, A::TEXT});
            on(S::CODE_FENCE, {C::FENCE_CLOSE}, {S::NORMAL, A::FENCE_CLOSE});

            fill(S::HTML_COMMENT, {S::HTML_COMMENT, A::COMMENT});
            on(S::HTML_COMMENT, {C::COMMENT_SINGLE, C::COMMENT_CLOSE}, {S::NORMAL, A::COMMENT});

            return table;
        }

        constexpr TransitionTable kTransitions = build_transition_table();
    
    } // namespace


    bool read_fence(std::string_view line, Fence &fence) {
        std::string_view t = trim_left(line);
        if (t.empty() || (t[0] != '`' && t[0] != '~')) return false;

        std::size_t n = 0;
        while (n < t.size() && t[n] == t[0]) n++;
        if (n < 3) return false;

        fence.mark = t.substr(0, n);
        fence.info = trim_left(t.substr(n));
        return true;
    }

    LineClass line_class_of(std::string_view line, State state, std::string_view active_fence) {
        if (line == "---") return LineClass::FRONT_DELIM;

        if (line.starts_with("<!--")) {
            return has(line, "-->") ? LineClass::COMMENT_SINGLE : LineClass::COMMENT_OPEN;
        }
        if (state == State::HTML_COMMENT && has(line, "-->")) return LineClass::COMMENT_CLOSE;

        if (!active_fence.empty() && closes_fence(line, active_fence)) {
            return LineClass::FENCE_CLOSE;
        }

        Fence fence;
        if (read_fence(line, fence)) return LineClass::FENCE_OPEN;
        if (has(line, "-->")) return LineClass::COMMENT_CLOSE;

        return LineClass::OTHER;
    }

    State next_state(State from, LineClass on) {
        return kTransitions[index(from)][index(on)].next;
    }

    Action action_of(State from, LineClass on) {
        return kTransitions[index(from)][index(on)].action;
    }


} // namespace genos::lexer