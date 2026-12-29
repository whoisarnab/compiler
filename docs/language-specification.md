# MiniLang Language Specification

## Types

- `int`: integer values
- `float`: floating-point values
- `bool`: `true` or `false`
- `string`: quoted text
- `void`: function with no return value

## Declarations

```text
let name: type = expression;
const name: type = expression;
```

Assignments use `name = expression;`.

## Operators

Arithmetic: `+`, `-`, `*`, `/`, `%`

Comparison: `==`, `!=`, `<`, `<=`, `>`, `>=`

Logical: `&&`, `||`, `!`

Operator precedence follows standard arithmetic and logical precedence.

## Control flow

```text
if (condition) { ... } else { ... }
while (condition) { ... }
```

## Functions

```text
fn add(a: int, b: int): int {
    return a + b;
}
```
