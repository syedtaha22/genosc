# Genos Semantic Specification

Validation rules applied to a parsed `Deck` AST.

## 1. Front Matter Schema

| Key | Value Shape | Constraint |
|---|---|---|
| `title` | Scalar | Required; must be non-empty |
| `subtitle` | Scalar | - |
| `summary` | Scalar | - |
| `author` | Scalar | - |
| `date` | Scalar | - |
| `version` | Scalar | - |
| `links` | List | - |
| `logo` | Scalar | - |
| `theme` | Scalar or Map | - |
| `closing` | Scalar | - |

- Unknown keys, duplicate keys, wrong value shapes, and a missing or empty `title:` report errors.

## 2. Deck and Slide Rules

- A deck must contain at least one `@slide`.
- Every `@slide` must have a non-empty title.
- Every `@slide` must begin with a lead paragraph (`PARAGRAPH`).
- A slide may hold at most one keyboard-navigable block (`@tabs`, `@steps`, or `@diagram` containing `@panel` or `@trace`).

## 3. Directive Schema

| Directive | Role | Allowed in Flow | Always Navigable | Min `@item` Count |
|---|---|---|---|---|
| `tabs` | Parted | No | Yes | 2 |
| `steps` | Parted | No | Yes | 2 |
| `cards` | Parted | No | No | 2 |
| `columns` | Parted | No | No | 2 |
| `stats` | Parted | No | No | 1 |
| `diagram` | Diagram | No | When `@panel` or `@trace` is present | - |
| `chart` | Tabular | Yes | No | - |
| `table` | Tabular | Yes | No | - |
| `matrices` | Matrices | Yes | No | - |
| `detail` | Detail | Yes | No | - |
| `note`, `tip`, `warning` | Callout | Yes | No | - |
| `quote` | Quote | Yes | No | - |
| `notes` | Notes | No | No | - |

### Nesting and Child Rules

- Unknown container directives report an error.
- `@item` and `@panel` are valid only as direct children of parted containers (`@item`) or `@diagram` (`@panel`).
- `@trace` is valid only as a direct child of `@diagram`.
- Parted containers (`@tabs`, `@steps`, `@cards`, `@columns`, `@stats`) accept only `@item` direct children and must meet their minimum `@item` count.
- `@diagram` accepts only `@trace` and `@panel` children after its raw diagram source.
- `@chart` and `@table` must contain exactly one `TABLE` child.
- `@detail` cannot contain navigable blocks (`@tabs`, `@steps`, or interactive `@diagram`).
- `@notes` may appear only directly on a slide.
