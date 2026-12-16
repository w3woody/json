# Using JSONParser

A guide to `JSONParser` — the document-oriented entry point to
ResilientJSON — with a complete worked example and a systematic tour of
every feature it offers.

For the package as a whole (DOM model, `JSONValue`, `JSONBuilder`,
`JSONToString`, streams, and the `JSONParserCore` SAX interface), see
[DOC.md](DOC.md). This document assumes you've read its conceptual
overview and focuses on one question: **how do I parse a document, and
what can I learn from the result?**

---

## What JSONParser is

`JSONParser` is the concrete parser in the pipeline: it borrows a
`JSONLexer`, which borrows a `PushBackInputStream`, and turns the byte
stream into a DOM of `JSONNode` objects:

```cpp
#include "JSONLexer.h"
#include "JSONParser.h"
#include "Streams.h"

using namespace resilientjson::json;
using namespace resilientjson::streams;

StringInputStream source(jsonText);   // any PushBackInputStream will do
JSONLexer lexer(source);              // borrows the stream
JSONParser parser(lexer);             // borrows the lexer

std::shared_ptr<const JSONNode> root = parser.parse();
```

Three responsibilities define its behavior, and this document walks
through each in turn:

1. **`parse()` delivers a result or gives up.** It returns the root node,
   or `nullptr` when the input had no deliverable top-level value at all.
2. **`errors` tells you what it had to fix.** Every warning and error the
   parser recovered from is recorded in its public `errors` array. A
   non-null result may carry any number of warnings.
3. **Recovery is aggressive.** Malformed structure is repaired — stray
   tokens skipped, missing separators assumed, mismatched or absent
   closers substituted — so a damaged document still yields most of its
   data.

Nothing in this pipeline throws. The parser's failure mode is a null
pointer plus an explanation in `errors`.

---

## A complete example

The scenario: a program loads a display configuration file that may have
been hand-edited — and may well be broken. It reports every repair the
parser made, recovers whatever document it can, and extracts each setting
with a sensible default so a damaged file degrades gracefully instead of
failing.

### The input

`display.json` — note the trailing comma in the nested object, the missing
commas between `display`/`backlight` and between `backlight`/`scales`, and
the trailing comma in the `scales` array:

```json
{
  "name": "workstation",
  "display": { "width": 2560, "height": 1440, "hz": 165, }
  "backlight": 80
  "scales": [1.0, 1.25, 1.5,],
  "hostname": "ws-01"
}
```

### The program

```cpp
//
//  configreport.cpp
//
//  Loads a possibly-malformed display configuration, reports every
//  repair the parser made, and extracts the settings the program
//  needs — each with a default so damage degrades gracefully.
//

#include <cstdio>
#include <iostream>
#include <memory>
#include <string>

#include "JSONLexer.h"
#include "JSONParser.h"
#include "JSONStringify.h"
#include "JSONValue.h"
#include "Streams.h"

using namespace resilientjson::json;
using namespace resilientjson::streams;

// Renders one diagnostic as a human-readable line. In a real program you
// would probably log these rather than print them.
std::string describe(const JSONError &err)
{
    std::string text;
    switch (err.getError()) {
        case JSONErrorType::CloseObjAfterComma:    text = "trailing comma before '}'"; break;
        case JSONErrorType::ObjMissingComma:       text = "missing ',' between members"; break;
        case JSONErrorType::CloseArrayAfterComma:  text = "trailing comma before ']'"; break;
        case JSONErrorType::ObjMissingColon:       text = "missing ':' after key"; break;
        case JSONErrorType::ObjKeyNotString:       text = "key is not a string"; break;
        case JSONErrorType::UnexpectedToken:       text = "unexpected token '" + err.getContext() + "'"; break;
        case JSONErrorType::UnexpectedEOF:         text = "unexpected end of input"; break;
        default:                                    text = "parse problem"; break;
    }
    return "line " + std::to_string(err.getLine()) + ": " + text;
}

int main()
{
    // ---- 1. Open the document -------------------------------------
    //
    // FileInputStream owns and closes the FILE, so it must be declared
    // first (destroyed last); BufferedInputStream borrows it.

    FILE *f = fopen("display.json", "rb");
    if (f == nullptr) {
        std::cerr << "cannot open display.json\n";
        return 1;
    }
    FileInputStream file(f);
    BufferedInputStream buffered(file);

    // ---- 2. Wire the parser ----------------------------------------
    //
    // The lexer borrows the stream; the parser borrows the lexer.
    // Keep all three alive across the parse.

    JSONLexer lexer(buffered);
    JSONParser parser(lexer);

    // ---- 3. Parse ---------------------------------------------------
    //
    // The result is the recovered document, or nullptr if the input
    // had no deliverable top-level value.

    std::shared_ptr<const JSONNode> root = parser.parse();

    // ---- 4. Report every repair -------------------------------------
    //
    // Warnings and errors accumulate together, in the order they were
    // seen. Warnings mean the document was repaired; errors mean the
    // parser had to stop descending somewhere.

    for (const auto &err: parser.errors) {
        std::cout << "repaired " << describe(err) << "\n";
    }

    if (root == nullptr) {
        std::cerr << "document unusable\n";
        return 1;
    }

    // ---- 5. Show the recovered document ------------------------------
    //
    // Re-serializing is the clearest way to see what the parser made
    // of the damage. (Keys come out sorted; objects are maps.)

    std::cout << "recovered: " << JSONToString(root, 0) << "\n";

    // ---- 6. Extract settings with defaults ---------------------------
    //
    // JSONValue makes deep traversal safe: a missing key, an
    // out-of-range index, or a type mismatch yields the default rather
    // than an error.

    JSONValue config(root);

    std::string name     = config.get("name").asString("unknown");
    std::string hostname = config.get("hostname").asString("localhost");
    int64_t     width    = config.get("display").get("width").asInteger(1920);
    int64_t     hz       = config.get("display").get("hz").asInteger(60);
    int64_t     backlight = config.get("backlight").asInteger(100);

    std::cout << name << " on " << hostname
              << " (" << width << " @" << hz << "Hz, backlight "
              << backlight << ")\n";

    // Arrays: check size() first, or just let the accessors default.
    JSONValue scales = config.get("scales");
    for (size_t i = 0; i < scales.size(); i++) {
        std::cout << "  scale " << i << ": "
                  << scales.get(i).asReal(1.0) << "\n";
    }

    // A key the damaged document never delivered simply defaults.
    int64_t refresh = config.get("refresh").asInteger(60);
    (void) refresh;

    return 0;
}
```

### The output

```
repaired line 3: trailing comma before '}'
repaired line 4: missing ',' between members
repaired line 5: missing ',' between members
repaired line 5: trailing comma before ']'
recovered: {"backlight":80,"display":{"height":1440,"hz":165,"width":2560},"hostname":"ws-01","name":"workstation","scales":[1.000000,1.250000,1.500000]}
workstation on ws-01 (2560 @165Hz, backlight 80)
  scale 0: 1
  scale 1: 1.25
  scale 2: 1.5
```

Every setting the program needs survived the damage. The four warnings
say exactly where the parser patched the document, and the re-serialized
form lets you eyeball the repair.

Two details in the output are worth pausing on:

- **Real numbers format with six fixed decimals.** `1.0` came back as
  `1.000000` because `JSONNumber` formats reals with `%lf`. The value is
  exact; only the rendering is verbose.
- **`scale 0: 1`** — the loop prints `asReal(1.0)` through the default
  stream inserter, which renders `1.0` as `1`. The parsed value is the
  real `1.0`.

---

## Feature tour

The example above used the main path. This section walks through the
remaining behaviors, each with a minimal illustration.

### Ownership and lifetime

The parser holds *references*, not ownership:

```
JSONParser  ──borrows──▶  JSONLexer  ──borrows──▶  PushBackInputStream
```

All three must outlive the parse. `parse()` does not close, drain, or
reset the stream beyond consuming the document's tokens — see
[Failure and trailing content](#failure-and-trailing-content) for what
"consuming" means here.

For file input, remember that `FileInputStream` owns and closes the
underlying `FILE *` (including from its destructor), and any wrapping
stream borrows the `FileInputStream` — declare the wrapper second so it
is destroyed first.

### The three outcomes of parse()

| Outcome | Root | `errors` | Meaning |
| --- | --- | --- | --- |
| Clean parse | non-null | empty | Well-formed input. |
| Recovered parse | non-null | one or more entries | Input was damaged; result is a best-effort repair. |
| Failed parse | `nullptr` | one or more entries | No deliverable top-level value existed. |

A non-null root is *not* a guarantee of well-formedness — always check
`errors` (or decide, as some callers do, to ignore warnings entirely).

```cpp
if (parser.parse() == nullptr) {
    // Empty input, a stray '}' or ']' at the root, an unrecognized
    // keyword such as 'foo' where a value should begin, and similar
    // inputs with no salvageable top-level value.
}
```

### Inspecting diagnostics

Each entry is a `JSONError` with three accessors:

```cpp
for (const auto &err: parser.errors) {
    uint32_t        line = err.getLine();      // 1-based line where seen
    JSONErrorType   code = err.getError();     // what went wrong
    std::string     ctx  = err.getContext();   // offending token, if any
}
```

Codes divide into **warnings** (values 0–127: the parser repaired the
problem and continued) and **errors** (values 0x80+: the parser had to
stop descending — though it still delivers whatever was gathered). The
full table, with the repair each code implies, is in
[DOC.md](DOC.md#errors-jsonerrorsh); the ones a DOM caller meets most
often are:

| Code | Severity | What the parser did |
| --- | --- | --- |
| `CloseObjAfterComma` | warning | Ignored the `,` before `}`. |
| `CloseArrayAfterComma` | warning | Ignored the `,` before `]`. |
| `ObjMissingColon` | warning | Parsed the next value as the key's value anyway. |
| `ObjMissingComma` | warning | Treated the next token as a new member. |
| `ArrayMissingComma` | warning | Treated the next value as a new element. |
| `ObjKeyNotString` | warning | Used the non-string token as the key anyway. |
| `CloseObjNotArray` / `CloseArrayNotObj` | warning | Accepted the mismatched closer as closing the open container. |
| `UnexpectedToken` | error | Skipped the token and retried where a value was expected; fatal at the root. |
| `UnexpectedEOF` | error | Input ran out; the enclosing container closes with what it has. |

### Recovery in practice

The repairs the example demonstrated, plus the edge cases worth knowing:

```cpp
// Trailing commas are dropped:
//   {"a": 1,}            →  {"a":1}              CloseObjAfterComma
//   [1, 2,]              →  [1,2]                CloseArrayAfterComma

// Missing separators are assumed:
//   {"a" 1}              →  {"a":1}              ObjMissingColon
//   {"a": 1 "b": 2}      →  {"a":1,"b":2}        ObjMissingComma
//   [1 2]                →  [1,2]                ArrayMissingComma

// Mismatched or absent closers close the open container:
//   {"a": [1}}           →  {"a":[1]}            CloseObjNotArray
//   [1}                  →  [1]                  CloseObjNotArray
//   {"a": 1]             →  {"a":1}              CloseArrayNotObj

// Unquoted keys are used as-is:
//   {a: 1}               →  {"a":1}              ObjKeyNotString

// Stray tokens where a value should be are skipped:
//   [1,,2]               →  [1,2]                UnexpectedToken (ctx ",")

// Truncation still yields what was gathered:
//   {"a": "abc           →  {"a":"abc"}          UnexpectedEOF
//   {"a": 1              →  {"a":1}              UnexpectedEOF
//   {                    →  {}                   (partial container)
//   {"a":                →  {}                   (partial container)
```

Errors accumulate in encounter order, each with its line, so a document
with several problems reports all of them — not just the first.

### Reusing a parser

`parse()` resets the parser's internal state — including the `errors`
array — on each call, so a reused parser never reports a previous
document's repairs:

```cpp
StringInputStream source("{\"a\": 1,}");
JSONLexer lexer(source);
JSONParser parser(lexer);

parser.parse();     // errors: CloseObjAfterComma
parser.parse();     // stream exhausted: errors holds only UnexpectedEOF,
                    // and the root is null
```

Note the boundary of that guarantee: it covers *parser* state, not stream
state. The lexer holds a reference to one stream, which the parse consumes,
so a second `parse()` on the same wiring sees an exhausted input. To parse
a new document, construct a fresh lexer and parser over the new stream —
both are cheap, non-owning objects.

### Failure and trailing content

An input with no deliverable root produces nothing:

```cpp
JSONTokenizer("")           == nullptr    // empty / whitespace only
JSONTokenizer("foo")        == nullptr    // unknown keyword at root
JSONTokenizer("}")          == nullptr    // stray closer at root
```

Conversely, once the first top-level value is complete, parsing stops —
the rest of the stream is unread and unreported:

```cpp
// {"a": 1}}  parses to {"a":1}; the second '}' is never seen.
// "1 2"      parses to 1;   the rest is never read.
```

The root need not be a container — `42`, `"text"`, `true`, and `null`
are all valid top-level values.
### Reading values with JSONValue

`parse()` hands you the raw DOM; `JSONValue` is how you read it without
defensive casting. The complete accessor contract:

```cpp
JSONValue config(root);

config.isEmpty();                  // no node at all (failed parse, missing key)
config.get("missing").isEmpty();   // true — distinct from JSON null
config.isNull();                   // true only for the JSON null literal

config.get("key").asString("");        // string contents; numbers coerce to text
config.get("key").asInteger(0);        // numbers coerce; strings yield the default
config.get("key").asReal(0.0);
config.get("key").asBoolean(false);    // any non-zero number is true
config.get("key").asJSONString("");    // node re-serialized as JSON text

config.get(0);                      // array element (empty if OOB)
config.get("arr").size();           // element count (0 if not an array)
```

Two distinctions the accessor set deliberately preserves:

- **Empty vs. null.** A missing key or a failed parse is *empty*
  (`isEmpty()`); the JSON literal `null` is a real node (`isNull()`). If
  you want "absent means null," pass `"null"` as the `asJSONString`
  default.
- **`asString` vs. `asJSONString`.** `asString` returns the *contents*
  of a string node (`abc`); `asJSONString` returns it re-serialized as
  JSON text (`"abc"`, quoted and escaped) — a value you can feed back to
  the parser.

Coercion across numeric types is always available: reals truncate toward
zero as integers, booleans read as 1/0, and numbers stringify as text.
Reading a value as the wrong broad type (a string as a number) returns
the default rather than guessing.

### The SAX relationship

`JSONParser` is itself a `JSONParserCore` subclass — the DOM is one
implementation of the event interface. When you don't want a DOM at all
(streaming a large document, validating structure, extracting one field),
subclass `JSONParserCore` directly, override its ten callbacks, and drive
the parse through the protected `parseFile()`:

```cpp
class FieldExtractor final : public JSONParserCore
{
public:
    explicit FieldExtractor(JSONLexer &l) : JSONParserCore(l) {}

    bool runParse() { return parseFile(); }   // expose the protected entry

    void null() override                                  {}
    void boolean(bool value) override                      {}
    void integer(int64_t value) override                   {}
    void real(double value) override                       {}
    void string(std::string &value) override               {}
    void startArray() override                             {}
    void endArray() override                               {}
    void startObject() override                            {}
    void endObject() override                              {}
    void objectKey(std::string &value) override            {}

    // … your state and logic here
};
```

Events arrive in strict document order (`objectKey` always precedes its
value; `startObject`/`endObject` bracket their members), and malformed
input still produces the full event stream for the *repaired* structure,
with repairs recorded in the inherited `errors` array. The complete
contract is documented in
[DOC.md](DOC.md#event-driven-parsing-with-jsonparsercore).

### When the convenience function is enough

If you don't need the diagnostics, `JSONTokenizer` collapses the whole
wiring into one call:

```cpp
auto root = JSONTokenizer(jsonText);        // or JSONTokenizer(stream)
```

It builds a `StringInputStream`, `JSONLexer`, and `JSONParser` internally
and returns `parser.parse()`. The tradeoff is exactly that internal
parser: its `errors` array dies with it, so use the explicit wiring
whenever you want to know *what* was repaired.

---

## Using the parser from Swift

The package is consumed from Swift through C++ interoperability (see the
building requirements in [DOC.md](DOC.md#building-and-interoperability-requirements)).
Parsing and value extraction express naturally:

```swift
import ResilientJSON
import CxxStdlib

let text = std.string("""
    { "name": "workstation", "display": { "width": 2560, } }
    """)

// Convenience path:
let root = resilientjson.json.JSONTokenizer(text)
let config = resilientjson.json.JSONValue(root)
if !config.isEmpty() {
    print(String(config.get("name").asString("unknown")))
    print(config.get("display").get("width").asInteger(1920))
}

// Explicit wiring, when you want the diagnostics:
let stream = resilientjson.streams.StringInputStream(text)
let lexer = resilientjson.json.JSONLexer(stream)
let parser = resilientjson.json.JSONParser(lexer)
let parsed = parser.parse()
for err in parser.errors {
    print(err.getLine(), err.getError())
}
```

Some things do *not* cross the interop boundary cleanly — the package's
own test support exists precisely because of these — and should be wrapped
in a thin C++ shim instead: upcasting between stream classes (passing a
`FileInputStream` where a `PushBackInputStream &` is expected), dynamic
casts across the `JSONNode` hierarchy, the fluent `JSONBuilder` chain, and
subclassing `JSONParserCore` from Swift.

---

## Quick reference

| Task | Call |
| --- | --- |
| Parse to a DOM | `parser.parse()` → root or `nullptr` |
| One-shot parse, no diagnostics | `JSONTokenizer(text)` |
| Was the document repaired? | `!parser.errors.empty()` |
| What broke, and where? | `err.getError()`, `err.getLine()`, `err.getContext()` |
| Did parsing fail outright? | root `== nullptr` |
| Read a value safely | `JSONValue(root).get("key").asInteger(default)` |
| Empty vs. JSON null | `isEmpty()` vs. `isNull()` |
| See the recovered document | `JSONToString(root, 0)` |
| Stream instead of DOM | subclass `JSONParserCore`, call `parseFile()` |
