# Writing JSON

A guide to the generation side of ResilientJSON — `JSONBuilder`, direct DOM
construction, and `JSONToString` — with a complete worked example and a
systematic tour of every feature it offers.

For the package as a whole (parsing, the DOM model, `JSONValue`, streams,
and error plumbing), see [DOC.md](DOC.md). For the parsing counterpart to
this document, see [PARSER.md](PARSER.md). This document covers one
question: **how do I produce a JSON document — and what exactly comes back
out?**

---

## What the writing toolkit is

Producing JSON runs through three pieces, any of which can be used alone:

```
 JSONBuilder            fluent, chainable constructor: a whole document
     │                  expressed as one statement, misuse rejected
     │                  with exceptions
     ├────────────▶  JSONNode tree  ◀────────────  direct construction
     │               (JSONObject / JSONArray /        (the builder's own
     │                JSONString / JSONNumber /        output is this too)
     │                JSONNull)
     ▼
 JSONToString           serializes any DOM to JSON text, compact or
                         pretty-printed
```

- **`JSONBuilder`** is the ergonomic path: `object()`, `array()`, `key()`,
  `value(...)`, `end()`, chained into a complete document, terminated by
  `build()`.
- **Direct construction** is the structural path: you create the
  `JSONNode` objects yourself and wire them together through the public
  `map` and `array` members. The builder produces exactly this kind of tree,
  so anything you can build by hand you can also build fluently, and the
  two mix freely.
- **`JSONToString`** serializes the result. It is the only serialization
  entry point — `JSONBuilder::toString()` is a shorthand for it.

The round trip closes through the parsing side: any DOM you produce here can
be handed to `JSONTokenizer` and come back equivalent.

---

## A complete example

The scenario: a program assembles an analytics event payload in memory,
serializes it compactly for transmission, validates the result by parsing it
back, and pretty-prints it for the log.

### The program

```cpp
//
//  payload.cpp
//
//  Builds an analytics event payload programmatically, serializes it for
//  transmission, validates it by re-parsing, and pretty-prints it for
//  logging.
//

#include <iostream>
#include <memory>
#include <string>

#include "JSONBuilder.h"
#include "JSONStringify.h"
#include "JSONTokenizer.h"
#include "JSONValue.h"

using namespace resilientjson::json;

int main()
{
    // ---- 1. Build the document -------------------------------------
    //
    // The chain reads top-down: open a container, add members or
    // elements, close it. Inside an object, key(k) stages the key that
    // the next value attaches to; put(k, v) is that pair in one step.

    JSONBuilder builder;
    builder.object()
        .put("event", std::string("screen_view"))
        .put("timestamp", 1751126400)
        .put("score", 0.75)
        .put("authenticated", true)
        .putNull("session")
        .key("user")
        .object()
            .put("id", std::string("u-1042"))
            .put("plan", std::string("pro"))
            .key("referrer")
            .nullValue()
            .end()
        .key("items")
        .array()
            .object()
                .put("sku", std::string("A17"))
                .put("qty", 2)
                .put("price", 19.99)
                .end()
            .object()
                .put("sku", std::string("B33"))
                .put("qty", 1)
                .put("price", 129.0)
                .end()
            .end()
        .end();

    std::shared_ptr<const JSONNode> payload = builder.build();

    // ---- 2. Serialize for transmission -------------------------------

    std::string wire = JSONToString(payload, 0);    // compact, one line
    std::cout << "POST /events\n" << wire << "\n\n";

    // ---- 3. Validate by parsing back ----------------------------------
    //
    // The payload was assembled in memory, so this is belt-and-braces —
    // but it costs nothing, and it catches any surprise in the
    // serialization before it reaches the wire.

    JSONValue check(JSONTokenizer(wire));
    if (check.isEmpty()) {
        std::cerr << "generated payload failed to re-parse\n";
        return 1;
    }
    std::cout << "re-parsed ok: " << check.get("items").size()
              << " item(s), user "
              << check.get("user").get("id").asString("?")
              << "\n\n";

    // ---- 4. Pretty-print for the log -----------------------------------

    std::cout << JSONToString(payload, 2) << "\n";

    return 0;
}
```

### The output

```
POST /events
{"authenticated":true,"event":"screen_view","items":[{"price":19.990000,"qty":2,"sku":"A17"},{"price":129.000000,"qty":1,"sku":"B33"}],"score":0.750000,"session":null,"timestamp":1751126400,"user":{"id":"u-1042","plan":"pro","referrer":null}}

re-parsed ok: 2 item(s), user u-1042

{
  "authenticated": true,
  "event": "screen_view",
  "items": [
    {
      "price": 19.990000,
      "qty": 2,
      "sku": "A17"
    },
    {
      "price": 129.000000,
      "qty": 1,
      "sku": "B33"
    }
  ],
  "score": 0.750000,
  "session": null,
  "timestamp": 1751126400,
  "user": {
    "id": "u-1042",
    "plan": "pro",
    "referrer": null
  }
}
```

Three things in the output are the DOM's structure showing through, and
each is explored below:

- **Keys are sorted, not insertion-ordered.** `authenticated` was added
  last but appears first: objects are `std::map`s.
- **Reals carry six fixed decimals.** `19.99` was stored as a `double` and
  comes back as `19.990000`.
- **`true`, `null`, and integers render canonically** — booleans as
  `true`/`false`, integers exactly, null as `null`.

---

## Feature tour

### The builder's grammar

Every chain method returns `*this`, so a document is one statement. The
rules the chain must obey:

| Method | Rule |
| --- | --- |
| `object()` / `array()` | Creates a container, attaches it at the current position, pushes it. May be the very first call (making it the root). |
| `key(k)` | Stages a key. Only valid when the innermost open container is an object, and no key may already be pending. |
| `value(...)` / `nullValue()` | Appends a scalar at the current position. Inside an object, it consumes the pending key — exactly one value per key. |
| `end()` | Pops the innermost container. Fails if a key is pending. |
| `build()` | Every container must be closed; returns the root. |

A staged key is the one piece of state the chain carries between calls:
`key("user").object()` opens an object *as the value of* `user`, and the
`end()` that closes it leaves the builder ready for the next member.

### Value types and overloads

`value()` and the `put()` shorthands exist for `std::string`, `const char *`,
`int64_t`, `double`, and `bool`, plus `nullValue()`/`putNull()` for null.
Each records its type faithfully: strings become `JSONString`, null becomes
`JSONNull`, and all three numeric types become `JSONNumber` — which
remembers whether it was constructed as an integer, a real, or a boolean
(see [JSONNumber](#jsonnumber-remembers-its-type) below).

Two overload details worth knowing:

- **Any integral type is accepted.** `put("qty", 2)` and `put("delta",
  -7)` store integers: integral arguments other than `bool` convert to
  `int64_t`. `bool` is excluded from that path, so `put("ok", true)`
  records a boolean. (Character literals are integral, so `value('c')`
  stores the number 99, not a string.)
- **String literals work as-is.** `put("k", "v")` binds to the `const
  char *` overload and stores the string `"v"`.

### The put shorthands

`put(k, v)` is `key(k).value(v)` in one step, for each value type, and
`putNull(k)` is `key(k).nullValue()`. Use them for flat members; reach for
the explicit `key`/`value` pair when the value is a container:

```cpp
builder.object()
    .put("version", 2)                  // flat member
    .key("meta")                        // container member: key, then
    .object()                           // open it, fill it, close it
        .put("beta", false)
        .end()
    .end();
```

### Misuse is an exception, not bad output

The builder rejects malformed constructions at the moment they happen, by
throwing `std::runtime_error` with a specific message. These are
programming errors — the right response is to fix the calling code, not to
catch and continue:

| Misuse | Message |
| --- | --- |
| `key()` when the innermost container is not an object | `"Key must be in object"` |
| `key()` twice before a value | `"Multiple key declarations"` |
| A value added inside an object with no pending key | `"Missing key"` |
| `end()` while a key is pending | `"Key must be followed by value"` |
| `end()` with nothing open | `"Unbalanced end"` |
| A second top-level value | `"Unbalanced Insert"` |
| `build()` with a container still open | `"Unclosed object or array"` |

```cpp
JSONBuilder b;
b.object()
    .key("a")
    .end();          // throws: "Key must be followed by value"
```

### Building the DOM directly

The builder is sugar over public data members; you can construct nodes by
hand and mix them with built ones freely:

```cpp
auto address = std::make_shared<JSONObject>();
address->map["city"] = std::make_shared<JSONString>("Seattle");
address->map["zip"]  = std::make_shared<JSONNumber>(98101);

auto root = std::make_shared<JSONObject>();
root->map["address"] = address;                   // hand-built subtree

// Any node serializes, however it was built:
std::string text = JSONToString(address, 2);
```

The two styles compose in both directions: a hand-built subtree can be
attached to a built document (or vice versa) simply by assigning the
`shared_ptr`, since everything is held as `const` nodes.

Points to keep in mind:

- `JSONObject::map` is a `std::map<std::string,
  std::shared_ptr<const JSONNode>>` — keys sort, and assigning a key that
  already exists **replaces** its value. (The builder behaves the same: a
  repeated `put` for one key leaves the last value standing.)
- `JSONArray::array` is a `std::vector` of the same shared pointer — order
  is preserved.
- Everything is held as `const` nodes; there is no mutation API, so a DOM
  is effectively immutable once assembled (a hand-built map can still be
  edited before serialization, of course).

### JSONNumber remembers its type

`JSONNumber` stores integers, reals, and booleans in one node, tagged with
the type it was constructed with. Its integer constructor accepts any
integral type — `int`, `size_t`, and the rest convert to `int64_t` — while
`bool` is kept distinct and records the boolean tag:

```cpp
JSONNumber::Type t = number.getType();   // JSONNumberInteger / Real / Boolean
```

Conversions across the tag are always available and never fail:

| Stored as | `intValue()` | `realValue()` | `boolValue()` | `stringValue()` |
| --- | --- | --- | --- | --- |
| integer `5` | `5` | `5.0` | `true` (non-zero) | `"5"` |
| real `2.5` | `2` (truncates) | `2.5` | `true` | `"2.500000"` |
| boolean `true` | `1` | `1.0` | `true` | `"true"` |

This is also why the parser's output round-trips: a literal with a `.` is
stored as a real, one without as an integer, and the tag survives
serialization because the formatting preserves the `.`.

### Serializing with JSONToString

```cpp
std::string JSONToString(std::shared_ptr<const JSONNode> root, int indent = 4);
```

`indent` is spaces per nesting level. `0` produces compact single-line
output; any other value pretty-prints (the default is 4).

**Escaping.** Strings are emitted with the shortest safe escaping:

| Character in the string | Emitted as |
| --- | --- |
| `"`, `\` | `\"`, `\\` |
| backspace, form feed, newline, carriage return, tab | `\b` `\f` `\n` `\r` `\t` |
| Other control characters, DEL (0x7F) | `\u00XX` |
| Printable ASCII (32–126) | passed through |
| Non-ASCII UTF-8 | `\uXXXX` (re-encoded from the decoded code point) |

Strings that need no escaping are passed through untouched.

**Numbers and booleans.** Integers format exactly (`%lld`); reals format
with six fixed decimals (`%lf`); booleans as `true`/`false`; null as
`null`.

**Empty containers.** In compact mode both stay on one line (`{}`, `[]`).
In pretty mode they differ: an empty array stays `[]`, but an empty object
emits `{`, a blank line, and `}` — the general layout applied to no
members.

**Null roots.** A `nullptr` root serializes to the empty string; a JSON
null root serializes to `null`. (So `JSONToString` of a failed parse
produces `""`, not a crash.)

### Known limitations

These are real boundaries of the current implementation; know them before
relying on a round trip:

- **Non-BMP characters do not survive.** The stringifier decodes UTF-8 up
  to three bytes; a four-byte sequence (any character beyond U+FFFF, such
  as emoji) is emitted as `\u0000`. Symmetrically, the lexer's `\uXXXX`
  decoding covers U+0000–U+FFFF only and does not join UTF-16 surrogate
  pairs, so `\ud83d\ude00` does not reconstruct an emoji.
- **Real formatting is fixed-point.** `2.5` becomes `2.500000`, and a real
  like `1e30` renders as a long fixed-decimal string. Values are exact
  doubles; only the rendering is lossy in appearance. If you need
  shortest-form numbers, this is not that stringifier.
- **Key order is not preserved.** Objects are maps; serialization sorts.
  If document order matters to your consumer, it is already lost at parse
  or build time.

### Round-tripping

The generation and parsing sides are designed to close the loop:

```cpp
std::string text  = JSONToString(payload, 0);      // build → text
auto        reparsed = JSONTokenizer(text);        // text → DOM
std::string again = JSONToString(reparsed, 0);     // DOM → text
// again == text, exactly
```

What is guaranteed: re-serializing a reparsed document is byte-identical —
the transformation reaches a fixed point after one pass. What is *not*
guaranteed is fidelity to the original text: between the first and second
serializations, key order is sorted, reals gain their six decimals, and
non-BMP characters collapse (as above). For anything where the exact bytes
matter — signatures, caches, golden tests — compare against the
re-serialized form, not the source.

### Validating built documents with JSONValue

The example's step 3 is a pattern worth keeping: parse the serialized
output back and read it through `JSONValue` to confirm the document says
what you think it says. The accessors never throw and never miss — a wrong
assumption yields the default you passed:

```cpp
JSONValue check(JSONTokenizer(wire));

if (check.isEmpty()) { /* serialization produced nothing parseable */ }

std::string event = check.get("event").asString("");
if (event.empty()) { /* the event field did not survive */ }

int64_t count = check.get("items").size();          // 0 if not an array
bool    ok    = check.get("authenticated").asBoolean(false);
```

The full accessor contract — coercion rules, empty versus null,
`asString` versus `asJSONString` — is documented in
[PARSER.md](PARSER.md#reading-values-with-jsonvalue).

---

## Using the writing toolkit from Swift

The fluent `JSONBuilder` chain does not express across the C++ interop
boundary — nor do the `shared_ptr` gymnastics of direct DOM construction —
which is exactly why the package's own test suite routes these operations
through a C++ support target (see the comment in `Package.swift`). The
practical pattern is a thin C++ shim with a flat interface:

```cpp
// EventPayload.h
#pragma once
#include <string>

std::string buildScreenViewPayload(const std::string &event,
                                   int64_t timestamp,
                                   const std::string &userId);
```

```cpp
// EventPayload.cpp
#include "EventPayload.h"
#include "JSONBuilder.h"
#include "JSONStringify.h"

using namespace resilientjson::json;

std::string buildScreenViewPayload(const std::string &event,
                                   int64_t timestamp,
                                   const std::string &userId)
{
    JSONBuilder builder;
    builder.object()
        .put("event", event)
        .put("timestamp", timestamp)
        .key("user")
        .object()
            .put("id", userId)
            .end()
        .end();
    return JSONToString(builder.build(), 0);
}
```

```swift
import ResilientJSON

let payload = buildScreenViewPayload("screen_view",
                                     timestamp: 1_751_126_400,
                                     userId: "u-1042")
// → {"event":"screen_view","timestamp":1751126400,"user":{"id":"u-1042"}}
```

Consuming the shim from Swift requires the same interop settings as the
package itself (C++17, `.interoperabilityMode(.Cxx)`, or
`SWIFT_OBJC_INTEROP_MODE = objcxx` in an Xcode project); see
[DOC.md](DOC.md#building-and-interoperability-requirements).

Reading values back from Swift *does* express naturally — `JSONTokenizer`
plus `JSONValue` work directly — so a Swift-side round trip typically looks
like: build through a C++ shim, parse and read through `JSONValue` in
Swift.

---

## Quick reference

| Task | Call |
| --- | --- |
| Start a document | `JSONBuilder b; b.object()` (or `array()`, or a bare `value(...)`) |
| Add an object member | `put(k, v)` or `key(k).value(v)` |
| Add a null member | `putNull(k)` |
| Add a container member | `key(k).object()` … `.end()` |
| Add an array element | `value(...)` / `nullValue()` / `object()` … `.end()` while the array is open |
| Integer values | any integral type works: `put("n", 2)` stores an `int64_t` |
| Close and finish | `.end()` back to the root, then `build()` |
| Serialize compactly | `JSONToString(root, 0)` |
| Serialize pretty | `JSONToString(root, 2)` (default indent: 4) |
| One-step serialize | `builder.toString()` |
| Validate output | `JSONValue(JSONTokenizer(text))` |
| Misuse | throws `std::runtime_error` with a specific message |
