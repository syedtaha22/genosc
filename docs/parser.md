# Genos Parser Specification

Context-free grammar and recursive-descent parsing rules for Genos Markdown (`.gmd`).

Nonterminals are in `TitleCase`; `empty` denotes the empty string; `DIRECTIVE(x)` matches a `DIRECTIVE` token whose `name` is `x`.

Terminals: `FRONT_DELIM`, `DIRECTIVE`, `FENCE_OPEN`, `FENCE_CLOSE`, `MATH_DELIM`, `HEADING`, `TABLE_ROW`, `QUOTE`, `LIST_ITEM`, `IMAGE`, `COMMENT`, `BLANK`, `TEXT`, `END_OF_FILE`.

## 1. Grammar

```text
Deck          -> FrontMatter Body END_OF_FILE
               | Body END_OF_FILE

FrontMatter   -> FRONT_DELIM FrontLines FRONT_DELIM
FrontLines    -> TEXT FrontLines
               | BLANK FrontLines
               | empty

Body          -> Trivia BodyItems
BodyItems     -> Section BodyItems
               | Slide BodyItems
               | empty
Section       -> DIRECTIVE(section) Trivia
Slide         -> DIRECTIVE(slide) Trivia BlockList

Trivia        -> COMMENT Trivia
               | BLANK Trivia
               | empty

BlockList     -> Block Trivia BlockList
               | empty

Block         -> CodeBlock
               | Container
               | Part
               | Trace
               | Heading
               | MathBlock
               | Table
               | List
               | Quote
               | Image
               | Paragraph

CodeBlock     -> FENCE_OPEN CodeLines FENCE_CLOSE
CodeLines     -> TEXT CodeLines
               | empty

Container     -> DIRECTIVE(other) Trivia BlockList DIRECTIVE(end)
               | DIRECTIVE(matrices) RawLines DIRECTIVE(end)
               | DIRECTIVE(diagram) DiagramBody DiagramTail DIRECTIVE(end)

RawLines      -> RawLine RawLines
               | empty
RawLine       -> TEXT | BLANK | HEADING | TABLE_ROW | QUOTE | LIST_ITEM
               | IMAGE | MATH_DELIM | FENCE_OPEN | FENCE_CLOSE | COMMENT

DiagramBody   -> RawLine DiagramBody
               | empty
DiagramTail   -> Trace Trivia DiagramTail
               | Part Trivia DiagramTail
               | empty

Part          -> DIRECTIVE(item) Trivia BlockList
               | DIRECTIVE(panel) Trivia BlockList

Trace         -> DIRECTIVE(trace)

Heading       -> HEADING

MathBlock     -> MATH_DELIM MathTail
MathTail      -> RawLine MathTail
               | empty

Table         -> TABLE_ROW TableRows
TableRows     -> TABLE_ROW TableRows
               | empty

List          -> LIST_ITEM ListTail
ListTail      -> LIST_ITEM ListTail
               | TEXT ListTail
               | empty

Quote         -> QUOTE QuoteLines
QuoteLines    -> QUOTE QuoteLines
               | empty

Image         -> IMAGE

Paragraph     -> TEXT TextLines
TextLines     -> TEXT TextLines
               | empty
```

## 2. Parsing Rules

- **Front matter**: Recognized only when the first token is `FRONT_DELIM`; unclosed front matter reports a syntax error at line 1. Each `TEXT` line inside `FrontLines` is parsed as `# ...` (comment, ignored), non-indented `key: [value]` (scalar or empty entry), indented `- item` (list item), or indented `subkey: value` (map entry). Matching surrounding single or double quotes are stripped from values.
- **Slides and sections**: `DIRECTIVE(section)` and `DIRECTIVE(slide)` carry their title in the token's `value` attribute. Any token outside a `@slide` reports a syntax error.
- **Containers**: `DIRECTIVE(other)` matches any directive other than `section`, `slide`, `end`, `item`, `panel`, `trace`, `matrices`, or `diagram`. If `DIRECTIVE(end)` carries a `value`, it must match the opening container's `name`.
- **Parts**: `DIRECTIVE(item)` and `DIRECTIVE(panel)` parse their `value` as `"Title" [args]` or a bare `Title`, then parse blocks until `DIRECTIVE(end)`, `DIRECTIVE(item)`, `DIRECTIVE(panel)`, `DIRECTIVE(trace)`, `DIRECTIVE(section)`, `DIRECTIVE(slide)`, or `END_OF_FILE`.
- **Header arguments**: Directive tails (`DIRECTIVE.value`) and code-fence info strings (`FENCE_OPEN.value`) are split on horizontal whitespace into positional (`bare` or `"quoted"`) and named (`key=value` or `key="quoted"`) arguments.
- **Math blocks**: `MathTail` stops once the current line (including `MATH_DELIM` itself for single-line `$$ ... $$`) ends with `$$`.
- **Lists**: `ListTail` consumes a `TEXT` token only when its raw line begins with a space (indented continuation).
- **Unclosed blocks**: Reaching `END_OF_FILE` inside `FrontMatter`, `CodeBlock`, `Container`, or `MathBlock` reports a syntax error.
- **Dedentation**: Raw line bodies (`CodeBlock`, `Table`, `Quote`, `List`, `@matrices`, `@diagram`) strip the minimum leading space count across all non-blank lines while preserving original 1-based line numbers.

## 3. AST Node Summary

| Node | Purpose |
|---|---|
| `Deck` | Root node: front matter entries, slides, syntax errors |
| `FrontMatterEntry` | Front matter key and value (`EMPTY`, `SCALAR`, `LIST`, `MAP`) |
| `Slide` | Slide title, active section, block list |
| `Node` | Recursive block (`CODE`, `CONTAINER`, `PART`, `TRACE`, `HEADING`, `MATH`, `TABLE`, `LIST`, `QUOTE`, `IMAGE`, `PARAGRAPH`) |
