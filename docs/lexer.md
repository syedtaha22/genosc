# Genos Lexical Specification

Lexical structure of Genos Markdown (`.gmd`): input normalization and line-level tokenization.

## 1. Input Normalization

Before tokenization, the input text is normalized into 1-based numbered lines:

1. **Byte Order Mark**: A leading BOM (`0xEF 0xBB 0xBF`) at the start of the file is stripped.
2. **Line splitting and line endings**: Lines are split on `CRLF` (`\r\n`), `LF` (`\n`), or standalone `CR` (`\r`) and numbered sequentially starting at `1`.
3. **Trailing whitespace**: Trailing horizontal whitespace (`0x20`, `0x09`) is stripped from each line.
4. **Tabs and control characters**:
   - Each remaining horizontal tab (`0x09`) is expanded to spaces up to the next 4-column tab stop: `4 - (column mod 4)`.
   - Every other control byte `< 0x20` as well as `DEL` (`0x7F`) is removed.

## 2. Line-Level Automaton

Line-level tokenization is defined by a complete deterministic finite automaton over normalized lines:

<p align="center">
  <img src="imgs/lexer-dfa.svg" alt="Genos lexer line-level automaton">
</p>

### Emitted Tokens per Transition

| State | Input Condition | Next State | Emitted Token |
|---|---|---|---|
| `Start` | `"---"` | `FrontMatter` | `FRONT_DELIM` |
| `Start` | ````open fence (``` / ~~~)```` | `CodeFence(c, n)` | `FENCE_OPEN` |
| `Start` | `col 0 "<!--", no "-->"` | `HtmlComment` | `COMMENT` |
| `Start` | `not "---", not fence, not unclosed "<!--"` | `Normal` | Per Section 3 |
| `FrontMatter` | `"---"` | `Normal` | `FRONT_DELIM` |
| `FrontMatter` | `not "---"` | `FrontMatter` | `BLANK` or `TEXT` |
| `Normal` | ````open fence (``` / ~~~)```` | `CodeFence(c, n)` | `FENCE_OPEN` |
| `Normal` | `col 0 "<!--", no "-->"` | `HtmlComment` | `COMMENT` |
| `Normal` | `not fence, not unclosed "<!--"` | `Normal` | Per Section 3 |
| `CodeFence(c, n)` | `close fence (c^m, m>=n)` | `Normal` | `FENCE_CLOSE` |
| `CodeFence(c, n)` | `not close fence` | `CodeFence(c, n)` | `TEXT` |
| `HtmlComment` | `contains "-->"` | `Normal` | `COMMENT` |
| `HtmlComment` | `no "-->"` | `HtmlComment` | `COMMENT` |

At end of input, the lexer emits `END_OF_FILE` with the next 1-based line number and terminates cleanly. Ending input in a non-accepting state (`FrontMatter`, `CodeFence`, or `HtmlComment`) is diagnosed by the parser.

## 3. Token Definitions (`Normal` State)

Every emitted token carries its 1-based `line` number, `kind`, full normalized `raw` line, and any extracted lexeme attributes below.

In `Normal` state (and on line 1 when not `---`), a line is matched by the **first** rule that applies:

| Priority | Token | Pattern | Extracted Attributes |
|---|---|---|---|
| 1 | `COMMENT` | `^"<!--".*` (column 0 only) | - |
| 2 | `BLANK` | `^[ \t]*$` | - |
| 3 | `FENCE_OPEN` | `^[ ]*` followed by `n >= 3` of `` ` `` or `~`, then optional `info` | `mark` = fence run, `info` = left-trimmed tail |
| 4 | `DIRECTIVE` | `^[ ]*@` + `ident` + (`$` or horizontal whitespace + `tail`) | `name` = `ident`, `value` = trimmed `tail` |
| 5 | `MATH_DELIM` | `^[ ]*\$\$` | - |
| 6 | `HEADING` | `^[ ]*(#{1,4}) ` + `text` | `level` = `1..4`, `value` = trimmed `text` |
| 7 | `TABLE_ROW` | `^[ ]*\|` | - |
| 8 | `QUOTE` | `^[ ]*>` | - |
| 9 | `LIST_ITEM` | `^[ ]*(- \|\* \|[0-9]+\. )` | - |
| 10 | `IMAGE` | `^[ ]*!\[` | - |
| 11 | `TEXT` | Any remaining line | - |

### Lexical Terminals

```ebnf
alpha       = "A".."Z" | "a".."z" ;
digit       = "0".."9" ;
ident_char  = alpha | digit | "_" | "-" ;
ident       = alpha , { ident_char } ;

fence_open  = { " " } , ( "```" , { "`" } | "~~~" , { "~" } ) , { any_char } ;
fence_close = { " " } , repeat(c, m >= n) , { " " } ;
```

## 4. Worked Example

Input:

````gmd
---
title: Demo
---

<!-- author note -->
@slide Overview
A short lead.

```cpp
int x = 1;
```
````

Emitted token sequence:

| Line | State (before -> after) | Token | Attributes |
|---|---|---|---|
| 1 | `Start -> FrontMatter` | `FRONT_DELIM` | |
| 2 | `FrontMatter -> FrontMatter` | `TEXT` | `raw = "title: Demo"` |
| 3 | `FrontMatter -> Normal` | `FRONT_DELIM` | |
| 4 | `Normal -> Normal` | `BLANK` | |
| 5 | `Normal -> Normal` | `COMMENT` | `raw = "<!-- author note -->"` |
| 6 | `Normal -> Normal` | `DIRECTIVE` | `name = "slide"`, `value = "Overview"` |
| 7 | `Normal -> Normal` | `TEXT` | `raw = "A short lead."` |
| 8 | `Normal -> Normal` | `BLANK` | |
| 9 | ``Normal -> CodeFence(`, 3)`` | `FENCE_OPEN` | ````mark = "```"````, `info = "cpp"` |
| 10 | ``CodeFence(`, 3) -> CodeFence(`, 3)`` | `TEXT` | `raw = "int x = 1;"` |
| 11 | ``CodeFence(`, 3) -> Normal`` | `FENCE_CLOSE` | ````mark = "```"```` |
| 12 | `Normal -> EOF` | `END_OF_FILE` | |
