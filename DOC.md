# ResilientJSON

An error-correcting JSON parser, DOM model, builder, and stringifier for C++ and Swift.

---

## Introduction

Most JSON parsers treat malformed input as a failure: they stop at the first
syntax error and deliver nothing. ResilientJSON takes the opposite approach.
It is designed for environments where the JSON being parsed may be broken —
truncated network responses, hand-edited configuration, or output from a
language model that forgot a closing bracket — and where getting *most* of the
document is more useful than getting none of it.

When ResilientJSON encounters a syntax problem it records a diagnostic, makes
a best-guess correction, and continues parsing. There is no guarantee that the
repaired document matches the intent of the malformed source, but it should
get relatively close, and every repair is reported so the caller can decide
how much to trust the result.

The package also supports the full round trip: parsing JSON text into an
in-memory DOM, reading values out of that DOM with a type-safe accessor
wrapper, building DOMs programmatically with a fluent builder, and
serializing DOMs back to JSON text.

### Building and interoperability requirements

ResilientJSON is a C++17 library. The parser's extension point
(`JSONParserCore`) relies on C++ virtual dispatch that Swift can only use
through C++ interoperability, so consumers must be compiled in C++ interop
mode:

- **C++ standard:** the package requires C++17 or greater
  (`cxxLanguageStandard: .cxx17`).
- **Swift Package Manager:** any target that imports `ResilientJSON` must set
  `.interoperabilityMode(.Cxx)` in its target definition.
- **Xcode projects:** set `SWIFT_OBJC_INTEROP_MODE = objcxx`
  ("C++ and Objective-C Interoperability"; the default is `objc`).

All public declarations live in one of three namespaces:

| Namespace | Contents |
| --- | --- |
| `resilientjson::json` | Parser, DOM, builder, stringifier, tokenizer |
| `resilientjson::streams` | Input/output stream abstractions used by the parser |
| `resilientjson::error` | `Result`/`ErrorRecord` error plumbing used by the streams |

---

## Conceptual Overview

### The parsing pipeline

Parsing proceeds through four collaborating pieces, each of which can be used
independently:

```
 input source
     │  (any resilientjson::streams::PushBackInputStream —
     │   StringInputStream, FileInputStream, BufferedInputStream, …)
     ▼
 JSONLexer            converts the byte stream into tokens:
     │                characters, strings (with escape decoding),
     │                keywords, and numbers
     ▼
 JSONParserCore       the recursive-descent grammar. Emits SAX-style
     │                events (startObject, integer, string, …) and
     │                records every warning/error it recovers from
     ▼
 JSONParser           a concrete JSONParserCore subclass that
     │                assembles a DOM of JSONNode objects
     ▼
 JSONNode tree        JSONObject / JSONArray / JSONString /
                      JSONNumber / JSONNull
     │
     ▼
 JSONValue            a null-object wrapper for safe traversal
                      and type-coercing access
```

`JSONTokenizer` is a convenience function that wires the whole pipeline
together and returns the finished DOM in one call.

### Two ways to consume the parse

**DOM parsing.** `JSONParser` (or the `JSONTokenizer` convenience function)
builds the entire document in memory and hands you a tree of `JSONNode`
objects. This is the right choice when you want random access to values and
don't mind holding the document. `JSONValue` wraps the resulting tree and
provides safe, defaulting accessors so that a missing key or a type mismatch
never crashes or throws — it just yields the default you supplied.

**Event-driven (SAX) parsing.** `JSONParserCore` is an abstract base class
that drives the grammar and calls virtual callbacks as it discovers values.
By subclassing it and overriding the callbacks you can react to values as
they stream past — building your own representation, validating structure, or
extracting just a few fields without materializing the whole document.
`JSONParser` is itself written this way, so the DOM is just one example of
what a subclass can do.

### Recovery semantics

Recovery is the defining behavior of the library. Problems encountered during
parsing fall into two severity classes, distinguished by the numeric value of
the `JSONErrorType` code:

- **Warnings (codes 0–127)** are problems the parser can repair. It records
  the warning, applies a correction (skips a stray token, substitutes the
  expected delimiter, closes a container early), and parsing continues. The
  recovered document typically contains everything the broken one did.
- **Errors (codes 128–255)** are problems that force the parser to stop
  descending — usually because the document structure itself has broken down
  (unexpected end of input, a token that cannot begin a value). Even then the
  parser tries to deliver whatever was gathered so far.

Every diagnostic is accumulated in the parser's public `errors` array as a
`JSONError` carrying the code, the line number, and (optionally) context such
as the offending token. Parsing itself does not throw and does not return an
error code for warnings: a successful parse may still carry many warnings,
and it is the caller's choice whether to inspect them.

The outcome of a parse is therefore one of three things:

1. **Clean parse** — a root node, empty `errors` array.
2. **Recovered parse** — a root node built from best-effort repairs, with one
   or more entries in `errors`.
3. **Failed parse** — no root node (`nullptr`), because the input had no
   deliverable top-level value at all (empty input, a stray `}`, an unknown
   keyword at the root). `errors` explains why.

See [Recovery behavior](#recovery-behavior) for the exact per-code behavior.

### Generation

The inverse direction is served by `JSONBuilder` — a fluent, chainable API
that constructs a DOM without an intermediate text form — and
`JSONToString`, which serializes any DOM back to JSON text, compactly or
pretty-printed. Misuse of the builder (a key outside an object, an unclosed
container) throws `std::runtime_error` with a descriptive message, so builder
bugs surface immediately rather than producing wrong output.

---

## Usage Guide

### Parsing JSON into memory

The shortest path is the `JSONTokenizer` convenience function, which accepts
either a `std::string` or any `PushBackInputStream`:

```cpp
#include "JSONTokenizer.h"
#include "JSONValue.h"

using namespace resilientjson::json;

// From a string:
std::shared_ptr<const JSONNode> doc = JSONTokenizer("{\"name\": \"woody\"}");

// From a file:
FILE *f = fopen("data.json", "rb");
FileInputStream file(f);                  // owns and closes the FILE
BufferedInputStream buffered(file);       // borrows the FileInputStream
std::shared_ptr<const JSONNode> doc2 = JSONTokenizer(buffered);
```

Note the ownership order for streams: `FileInputStream` owns and closes the
`FILE *`, and any wrapping stream borrows it — so declare the wrapper second
and it is destroyed first.

Wrap the resulting node in a `JSONValue` for access. Every lookup that
cannot be satisfied — a missing key, an out-of-range index, a type mismatch —
returns an empty `JSONValue` or the default you pass, so deep traversal never
needs checking:

```cpp
JSONValue value(doc);

std::string name  = value.get("name").asString("");        // "woody"
int64_t     age   = value.get("address").get("zip")
                        .asInteger(-1);                    // default if absent
bool        ok    = value.get("tags").get(0).asBoolean(false);
size_t      count = value.get("tags").size();              // 0 if not an array
```

`JSONValue` distinguishes three states that are easy to confuse:

- **Empty** (`isEmpty()`): no node at all — the key was missing, the index
  was out of range, or the parse produced no root.
- **Null** (`isNull()`): the document actually contained the JSON literal
  `null`.
- **Present**: some other kind of node.

Primitive accessors coerce across types: an integer reads as a real and as a
non-zero boolean; a real truncates toward zero as an integer; a boolean reads
as `1`/`0` and as `"true"`/`"false"`. Accessing a value as the wrong broad
type (a string as a number) returns the supplied default. `asString` returns
the *contents* of a string node, while `asJSONString` re-serializes the node
as JSON text (so a string comes back quoted and escaped — the result can be
fed back to `JSONTokenizer`).

After parsing, inspect the public `errors` array on the parser (see below) if
you need to know whether the document was repaired. Note that the
`JSONTokenizer` convenience function does not expose the parser object, so
its diagnostics are not retrievable through it; use the explicit
lexer/parser wiring when you need the error list.

### Recovery behavior

The parser repairs each of the common malformations and keeps going. The
table below shows the diagnostic recorded and the repair applied:

| Input | Diagnostic (warning) | Recovered result |
| --- | --- | --- |
| `{"a": 1,}` | `CloseObjAfterComma` | `{"a":1}` |
| `[1, 2,]` | `CloseArrayAfterComma` | `[1,2]` |
| `{"a" 1}` | `ObjMissingColon` | `{"a":1}` |
| `{"a": 1 "b": 2}` | `ObjMissingComma` | `{"a":1,"b":2}` |
| `[1 2]` | `ArrayMissingComma` | `[1,2]` |
| `{a: 1}` | `ObjKeyNotString` | `{"a":1}` (key token used as-is) |
| `{"a": [1}}` | `CloseObjNotArray` | `{"a":[1]}` (the `}` closes the array) |
| `[1}` | `CloseObjNotArray` | `[1]` |
| `{"a": 1]}` | `CloseArrayNotObj` | `{"a":1}` |
| `[1,,2]` | `UnexpectedToken` (context `","`) | `[1,2]` (stray token skipped) |
| `{"a": "abc` | `UnexpectedEOF` | `{"a":"abc"}` (unterminated string ends at EOF) |
| `{"a": 1` | `UnexpectedEOF` | `{"a":1}` |

Additional guarantees worth knowing:

- **Errors accumulate in order.** A document with several problems reports
  every one of them, each with the line on which it was seen.
- **Partial results.** An unclosed container yields whatever was gathered
  before the input ran out: `{` parses to `{}`, `[` to `[]`, and
  `{"a":` to `{}`.
- **Trailing content is ignored.** Once the first top-level value is
  complete, the rest of the stream is unread and unconsumed:
  `{"a": 1}}` parses to `{"a":1}`, and `1 2` yields `1`.
- **Unrecoverable input yields nothing.** Inputs with no deliverable root
  value — empty or whitespace-only input, a bare `}` or `]`, an unrecognized
  keyword such as `foo` at the root — produce a `nullptr` root.

To read the diagnostics, wire the pipeline explicitly and inspect the
parser's `errors` array after parsing:

```cpp
StringInputStream is("{\"a\" 1,}");
JSONLexer lexer(is);
JSONParser parser(lexer);

auto root = parser.parse();          // recovered document (or nullptr)
for (const auto &err: parser.errors) {
    // err.getLine()      -> line number (1-based)
    // err.getError()     -> JSONErrorType code
    // err.getContext()   -> offending token, when applicable
}
// ObjMissingColon on line 1, CloseObjAfterComma on line 1
```

### Event-driven parsing with JSONParserCore

To consume the parse as a stream of events instead of building a DOM,
subclass `JSONParserCore` and override its ten callbacks. The extension
pattern has three parts:

1. Subclass `JSONParserCore`, passing the `JSONLexer` through to the base
   constructor.
2. Override the callbacks you care about (all ten are pure virtual, so all
   must be overridden, but unused ones may be empty).
3. Expose the protected `parseFile()` through a public method of your
   subclass — it is the entry point that runs the grammar.

```cpp
class SummarizerParser final : public JSONParserCore
{
public:
    explicit SummarizerParser(JSONLexer &l) : JSONParserCore(l) {}

    bool runParse() { return parseFile(); }   // expose the protected entry

    void null() override                                   { /* … */ }
    void boolean(bool value) override                      { /* … */ }
    void integer(int64_t value) override
    {
        total += value;
        count++;
    }
    void real(double value) override                       { /* … */ }
    void string(std::string &value) override               { /* … */ }
    void startArray() override                             { depth++; }
    void endArray() override                               { depth--; }
    void startObject() override                            { depth++; }
    void endObject() override                              { depth--; }
    void objectKey(std::string &value) override            { /* … */ }

private:
    int64_t total = 0;
    int     count = 0;
    int     depth = 0;
};

StringInputStream is(jsonText);
JSONLexer lexer(is);
SummarizerParser parser(lexer);
bool ok = parser.runParse();
// Recovered malformed input still produces its full event stream;
// parser.errors holds the repairs that were applied.
```

**Event ordering contract.** Events arrive in strict document order:

- `startObject` is followed by alternating `objectKey` / value events, then
  `endObject`. A key is *always* reported before its value.
- `startArray` is followed by its value events, then `endArray`.
- Scalars (`null`, `boolean`, `integer`, `real`, `string`) are single events.
- A number without a `.` in its literal is reported via `integer` (parsed
  with `atoll`); one containing a `.` is reported via `real` (parsed with
  `atof`). Exponent forms (`1.5e-3`) contain a `.`, so they arrive as
  `real`.
- `parseFile()` returns `true` when a top-level value was delivered,
  `false` when the input had no deliverable root. Events already emitted are
  not retracted on failure, and warnings encountered along the way are
  recorded in `errors` regardless of the return value.

Because recovery happens inside the grammar, an event-driven parser sees the
*repaired* stream: malformed input such as `{"a":1,}` still produces the
complete, well-formed event sequence, with the repair noted in `errors`.

### Tokenizing with JSONLexer

Below the grammar sits `JSONLexer`, which converts a `PushBackInputStream`
into a token stream. It reads 8-bit bytes and makes no assumptions about
character encoding, so UTF-8 input passes through correctly — with one
caveat: `\uXXXX` escapes inside strings are decoded and re-encoded as UTF-8,
which is wrong if your source encoding is not UTF-8.

```cpp
StringInputStream is("[1, \"hi\", true]");
JSONLexer lexer(is);

for (;;) {
    int16_t token = lexer.readToken();
    if (token == -1) break;                        // EOF
    switch (token) {
        case static_cast<int16_t>(JSONLexerToken::String):
            // lexer.token holds the decoded string contents
            break;
        case static_cast<int16_t>(JSONLexerToken::Token):
            // lexer.token holds a keyword such as "true" or "null"
            break;
        case static_cast<int16_t>(JSONLexerToken::Number):
            // lexer.token holds the literal digits
            break;
        default:
            // any other token: the token IS the character code
            break;
    }
}
```

The lexer's behaviors worth knowing:

- Whitespace between tokens is skipped.
- Strings have their escapes decoded (`\n`, `\t`, `\"`, `\\`, `\uXXXX` →
  UTF-8). An **unterminated string** at EOF still yields the characters
  gathered so far as a `String` token.
- Keyword-like runs of letters, digits, and `_` become a single `Token`
  (the lexer does not validate that it is `true`/`false`/`null` — that is
  the parser's job).
- A `-` not followed by a digit is returned as the character token `'-'`,
  not as part of a number.
- `pushToken()` re-delivers exactly one token (including a synthetic EOF);
  `getLine()` reports the line on which the last token began.

### Building JSON with JSONBuilder

`JSONBuilder` constructs a DOM through a fluent chain. Every method returns
`*this`, so a whole document can be expressed as one statement:

```cpp
JSONBuilder builder;
builder.object()
    .put("name", std::string("woody"))
    .put("age", 42)
    .put("score", 9.5)
    .put("active", true)
    .putNull("pet")
    .key("list")
    .array()
        .value(1)
        .value(std::string("two"))
        .object()
            .put("deep", -7)
            .end()
        .end()
    .end();

std::shared_ptr<const JSONNode> doc = builder.build();
```

The grammar of the chain is: `object()`/`array()` open a container and push
it; `key(k)` stages a key inside an object (the next value event attaches to
it); `value(...)`/`nullValue()` append a scalar; `end()` pops a container;
`build()` requires every container to be closed and returns the root.

Misuse throws `std::runtime_error` rather than producing a wrong document:

| Misuse | Message |
| --- | --- |
| `key()` when the innermost container is not an object | `"Key must be in object"` |
| `key()` twice before a value | `"Multiple key declarations"` |
| A value added inside an object with no pending key | `"Missing key"` |
| `end()` while a key is pending | `"Key must be followed by value"` |
| `end()` with nothing open | `"Unbalanced end"` |
| A second top-level value | `"Unbalanced Insert"` |
| `build()` with a container still open | `"Unclosed object or array"` |

`toString()` is a shorthand for `JSONToString(build())` using the default
indent.

### Stringifying with JSONToString

`JSONToString(root, indent)` serializes a DOM. `indent` is the number of
spaces per nesting level; `0` produces compact single-line output, and the
default is 4:

```cpp
JSONToString(doc, 0);   // {"a":1,"b":[1,2]}
JSONToString(doc, 2);   // pretty-printed, two spaces per level
JSONToString(doc);      // pretty-printed, four spaces per level (default)
```

#### JSONNumber : JSONNode

Serialization characteristics:

- **Object keys are emitted in sorted order**, because objects are stored in
  a `std::map`. Document key order is not preserved.
- Strings are escaped: `\b \f \n \r \t \" \\` use their short forms; other
  control characters and DEL become `\u00XX`; non-ASCII UTF-8 sequences are
  re-emitted as `\uXXXX`.
- Real numbers format with six fixed decimal places (`2.5` → `2.500000`);
  integers and booleans format as `42`, `true`, `false`.
- A `nullptr` root serializes to the empty string; a JSON null root
  serializes to `null`.
- Pretty printing of an empty object emits `{\n\n}` (the general object
  layout applied to no members), while an empty array stays on one line as
  `[]`.

---

## API Reference

All types are in namespace `resilientjson::json` unless otherwise noted.

### DOM: JSONData.h

#### JSONNode

Abstract base class of every DOM value. Virtual destructor; no other
interface. Nodes are held as `std::shared_ptr<const JSONNode>`; concrete
type is determined with `std::dynamic_pointer_cast`.

#### JSONString : JSONNode

- `JSONString()` / `JSONString(const std::string &val)`
- `const std::string string` — the decoded string contents.

#### JSONNumber : JSONNode

Represents integers, reals, **and** booleans in one node type.

- `enum Type { JSONNumberInteger, JSONNumberReal, JSONNumberBoolean }`
- `JSONNumber(int64_t)` / `JSONNumber(double)` / `JSONNumber(bool)` —
  each records its type. Any other integral type (`int`, `size_t`, …)
  converts to `int64_t` via a constrained template; `bool` is excluded
  from that path, so the boolean tag stays distinct.
- `Type getType() const`
- `int64_t intValue() const` — reals truncate toward zero; booleans become
  1/0.
- `double realValue() const` — booleans become 1/0.
- `bool boolValue() const` — any non-zero numeric value is `true`.
- `std::string stringValue() const` — integers via `%lld`; reals via `%lf`
  (six fixed decimals); booleans as `"true"`/`"false"`.

#### JSONNull : JSONNode

Marker node for the JSON `null` literal. No members.

#### JSONObject : JSONNode

- `std::map<std::string, std::shared_ptr<const JSONNode>> map` — keys are
  ordered (and therefore serialized in sorted order); inserting a duplicate
  key replaces the previous value.

#### JSONArray : JSONNode

- `std::vector<std::shared_ptr<const JSONNode>> array` — order-preserving.

### JSONValue.h

`JSONValue` — null-object wrapper around a `shared_ptr<const JSONNode>` for
safe traversal. Every accessor tolerates empty nodes and type mismatches.

| Member | Contract |
| --- | --- |
| `JSONValue(std::shared_ptr<const JSONNode> value)` | Wraps a node; `nullptr` yields an empty value. |
| `bool isEmpty() const` | True when no node is wrapped (missing key, bad index, failed parse). Distinct from JSON null. |
| `bool isNull() const` | True only when the wrapped node is a `JSONNull`. |
| `JSONValue get(const std::string &key) const` | Object lookup; empty value if not an object or key absent. |
| `JSONValue get(size_t index) const` | Array lookup; empty value if not an array or index out of range. |
| `size_t size() const` | Array element count; 0 if not an array. |
| `bool asBoolean(bool defValue = false) const` | Boolean coercion of a `JSONNumber`; default otherwise. |
| `int64_t asInteger(int64_t defValue = 0) const` | Integer coercion; default if not a number. |
| `double asReal(double defValue = 0) const` | Real coercion; default if not a number. |
| `std::string asString(const std::string &defValue = "") const` | String contents of a string node; numeric text for numbers; default for null, containers, and empty. |
| `std::string asJSONString(const std::string &defValue = "") const` | The node re-serialized as JSON text (strings quoted and escaped); default when empty. |

### Errors: JSONErrors.h

`JSONErrorType : uint8_t` — diagnostics recorded during parsing. Codes
below `0x80` are recoverable warnings; codes `0x80` and above are errors
that stop the parser from descending further.

| Code | Severity | Meaning |
| --- | --- | --- |
| `None` | — | No error. |
| `CloseObjAfterComma` | warning | Object ended with `,}`. |
| `CloseArrayNotObj` | warning | `]` seen where the object expected `}`. |
| `ObjKeyNotString` | warning | Object key was not a string; the token is used as the key anyway. |
| `ObjMissingColon` | warning | `:` missing after a key; parsing continues with the value. |
| `ObjMissingComma` | warning | Key/value pairs not separated by `,`. |
| `CloseArrayAfterComma` | warning | Array ended with `,]`. |
| `CloseObjNotArray` | warning | `}` seen where the array expected `]`; it closes the array anyway. |
| `ArrayMissingComma` | warning | Array items not separated by `,`. |
| `UnexpectedEOF` (0x80) | error | End of input reached mid-structure. |
| `UnexpectedToken` | error | Illegal token; carries the token as context. Skipped and retried where a value was expected; fatal at the root. |
| `UnbalancedCloseTokens` | error | Parser's internal stack was unbalanced at completion. |
| `InternalWrapped` | error | Internal: more than one top-level value delivered. |
| `InternalUnwrapped` | error | Internal: a value arrived with no enclosing container on the stack. |

`JSONError` — one recorded diagnostic.

- `JSONError(uint32_t line, JSONErrorType err, const std::string &ctx)`
- `uint32_t getLine() const` — 1-based line on which the problem was seen.
- `JSONErrorType getError() const`
- `std::string getContext() const` — additional context (e.g. the illegal
  token), empty when none applies.

### Parsing: JSONParserCore.h and JSONParser.h

#### JSONParserCore

Abstract SAX-style parser. Constructed with a `JSONLexer &` it does not
own. The grammar is driven by the protected `parseFile()`; subclasses
override the callbacks.

**Public:**

- `std::vector<JSONError> errors` — every warning and error encountered,
  in encounter order. Cleared at the start of each `parseFile()` call.

**Protected:**

- `bool parseFile()` — runs the grammar over the lexer's stream. Returns
  `true` if a top-level value was delivered, `false` if the input had no
  deliverable root. Intended to be invoked from a public method of the
  subclass.
- `void error(JSONErrorType errCode, std::string opt = "")` — records a
  diagnostic at the lexer's current line.

**Virtual callbacks (all pure virtual):**

| Callback | Fired when |
| --- | --- |
| `void null()` | The `null` literal is read. |
| `void boolean(bool value)` | `true` or `false`. |
| `void integer(int64_t value)` | A numeric literal with no `.` (converted via `atoll`). |
| `void real(double value)` | A numeric literal containing `.` (converted via `atof`). |
| `void string(std::string &value)` | A string token; `value` is the decoded contents. |
| `void startArray()` / `void endArray()` | `[` seen / the array closes. |
| `void startObject()` / `void endObject()` | `{` seen / the object closes. |
| `void objectKey(std::string &value)` | An object key, always before its value. |

Events fire in strict document order, and malformed input still produces a
full event stream for the recovered structure (see
[Event ordering contract](#event-ordering-contract)).

#### JSONParser : JSONParserCore

Concrete subclass that assembles a DOM. Constructed with a `JSONLexer &`.

- `std::shared_ptr<const JSONNode> parse()` — runs the parse and returns
  the root node, or `nullptr` if the errors were too catastrophic to
  deliver one. Resets its internal state (and, via `parseFile()`, the
  `errors` array) on each call, so one parser can be reused. Public
  `errors` holds the diagnostics afterward.
- All ten SAX callbacks are overridden to build nodes: scalars become
  `JSONNull`/`JSONNumber`/`JSONString`; `startObject`/`startArray` create
  and push a container; `endObject`/`endArray` pop; `objectKey` stages the
  key for the next value.

### Tokenizing: JSONLexer.h and JSONTokenizer.h

#### JSONLexerToken : int16_t

Extended token values returned by `readToken()` alongside character codes:
`String = 256`, `Token`, `Number`. Any other return value is the literal
character code of a single-character token.

#### JSONLexer

Byte-oriented tokenizer over a `PushBackInputStream &` it does not own.
Assumes 8-bit bytes (UTF-8 passes through); `\uXXXX` escapes are converted
to UTF-8 within strings.

| Member | Contract |
| --- | --- |
| `explicit JSONLexer(PushBackInputStream &f)` | Binds to a stream it does not own. |
| `int16_t readToken()` | Next token, skipping whitespace. Returns one of `JSONLexerToken`, a character code, or `-1` at EOF. Strings and keywords/numbers leave their text in `token`. Unterminated strings yield what was gathered. |
[Stringifying](#stringifying-with-jsontostring) for escaping and number
| `std::string token` | Text of the last `String`/`Token`/`Number` read — decoded for strings, literal digits for numbers. |
| `uint32_t getLine() const` | Line on which the last token was read (1-based). |

#### JSONTokenizer (free functions)

- `std::shared_ptr<const JSONNode> JSONTokenizer(PushBackInputStream &is)`
- `std::shared_ptr<const JSONNode> JSONTokenizer(const std::string &input)`

Convenience wrappers that wire a `JSONLexer` to a `JSONParser` and return
the parsed root, or `nullptr` on unrecoverable input. Diagnostics are not
exposed through these functions.

### Building: JSONBuilder.h

`JSONBuilder` — fluent DOM constructor. All chain methods return `*this`;
misuse throws `std::runtime_error` (messages listed in
[Building JSON](#building-json-with-jsonbuilder)).

| Member | Contract |
| --- | --- |
| `JSONBuilder &object()` | Creates a `JSONObject`, attaches it to the current position, pushes it. |
| `JSONBuilder &array()` | Creates a `JSONArray`, attaches it, pushes it. |
| `JSONBuilder &end()` | Pops the innermost container. Fails if a key is pending or nothing is open. |
| `JSONBuilder &key(const std::string &key)` | Stages a key; must be inside an object, and no key may be pending. |
| `JSONBuilder &value(...)` | Appends a value (`std::string`, `const char *`, `int64_t`, `double`, `bool`; any other integral type converts to `int64_t`). Inside an object, consumes a pending key. |
| `JSONBuilder &nullValue()` | Appends a JSON null. |
| `put(k, v)` overloads | `key(k).value(v)` shorthand for each value type (including the integral conversion), plus `putNull(k)`. |
| `std::shared_ptr<const JSONNode> build() const` | Returns the root; throws if any container is still open. Does not close or reset the builder. |
| `std::string toString() const` | `JSONToString(build())` with the default indent. |

### Stringifying: JSONStringify.h

- `extern std::string JSONToString(std::shared_ptr<const JSONNode> root,
  int indent = 4)` — serializes a DOM. `indent` is spaces per level; `0`
  yields compact output. Object keys are emitted sorted; see
  [Stringifying](#stringifying-with-isontostring) for escaping and number
  formatting details.

### Streams: Streams.h (namespace resilientjson::streams)

The parser reads through these abstractions; any `PushBackInputStream`
serves as input.

#### InputStream (abstract)

- `virtual Result<size_t> read(void *buffer, size_t size) = 0`
- `virtual Result<uint8_t> readByte()` — built on `read`.
- `virtual bool eof() const = 0`
- `virtual void close()`

#### PushBackInputStream : InputStream

- `virtual ErrorResult push(uint8_t byte) = 0` — push back **one** byte;
  more than one may overflow.
- `virtual Result<std::string> readLine()` — reads through `\n`, `\r`, or
  `\r\n`; returns whatever was gathered at EOF.

#### BufferedInputStream : PushBackInputStream

- `BufferedInputStream(InputStream &is, size_t reserve = 4096)` — wraps and
  borrows another stream.
- `read` never blocks to fill the request: it returns what is available
  (at least one byte unless EOF), which may be less than `size`.
- `push` supports up to 8 pushed-back bytes (LIFO); further pushes fail with
  `Error::pushBackOverflow`.
- `void reset()` — discards buffered and pushed-back data; the next read
  goes back to the underlying stream.
- `eof()` is true only when both the buffer is drained and the underlying
  stream is at EOF.

#### FileInputStream : InputStream

- `FileInputStream(FILE *f)` — **owns and closes** the `FILE *`, including
  from the destructor. Declare any wrapping stream after it.

#### StringInputStream : PushBackInputStream

- `StringInputStream(const std::string &str)` — reads from an in-memory
  string (copied). `push` rewinds the read position by one byte.

#### OutputStream (abstract)

- `virtual ErrorResult write(const void *buffer, size_t size) = 0`
- `virtual ErrorResult flush()`, `virtual void close()` — no-op defaults.

### Error plumbing: Errors.h (namespace resilientjson::error)

The stream layer reports failures with a `Result`/`ErrorRecord` pair. The
`Error` enumeration is shared with the wider codebase; the codes the JSON
layer can produce are `success`, `eof`, `unimplemented`, and
`pushBackOverflow`.

- `enum class Error : int16_t` — master error code list (`success = 0` is
  reserved so the type interoperates with Swift).
- `enum class OSErrorType : int16_t { none, ssl, posix }` — whether an
  OS-level code accompanies the error.
- `struct ErrorRecord` — an `Error` plus optional OS error context;
  `std::string toString()` renders a human-readable description.
- `template<typename T> class Result<T>` — a value-or-error container:
  - Constructible from `T`, `ErrorRecord`, or a bare `Error`.
  - `explicit operator bool()` — true when holding a value.
  - `operator*` / `operator->` — access the value; throws
    `std::runtime_error` if holding an error.
  - `ErrorRecord& error()` — access the error; throws if holding a value.
- `struct Void {}` and `using ErrorResult = Result<Void>` — the error-only
  result form; `constexpr Void Success{}` is the returned value on success.
