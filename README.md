# ResilientJSON

An error-correcting JSON parser, builder, and stringifier for C++ and Swift.

Most JSON parsers reject malformed input at the first syntax error.
ResilientJSON takes the opposite approach: when it encounters broken JSON —
a truncated response, a hand-edited config file, a missing comma or a stray
trailing comma — it records a diagnostic, makes a best-guess repair, and
keeps parsing. A damaged document still yields most of its data, and every
repair is reported so you can decide how much to trust the result.

On top of the parser, the package provides:

- A **DOM model** (`JSONObject`, `JSONArray`, `JSONString`, `JSONNumber`,
  `JSONNull`) with a safe accessor wrapper (`JSONValue`) that never throws.
- A **fluent builder** (`JSONBuilder`) for constructing documents
  programmatically, with misuse rejected by exceptions.
- A **stringifier** (`JSONToString`) for compact or pretty-printed output.
- An **event-driven (SAX) interface** (`JSONParserCore`) for parsing without
  building a DOM.

## Installation

ResilientJSON is a C++17 library distributed as a Swift package, and it
requires C++ interoperability:

- **Swift Package Manager:** any target that imports `ResilientJSON` must
  enable C++ interop and build with C++17 or later:

  ```swift
  .target(
      name: "MyApp",
      dependencies: ["ResilientJSON"],
      swiftSettings: [.interoperabilityMode(.Cxx)],
      cxxSettings: [ .define("HAVE_CXX17", .when(platforms: [.macOS])) ]
  )
  ```

  (Set the C++ standard to `gnu++17` or newer in your build settings.)

- **Xcode projects:** set `SWIFT_OBJC_INTEROP_MODE = objcxx`
  ("C++ and Objective-C Interoperability"; the default is `objc`).

  ```swift
  .target(
      name: "MyApp",
      dependencies: ["ResilientJSON"],
      swiftSettings: [.interoperabilityMode(.Cxx)]
  )
  ```

  The package itself builds as C++17; make sure your build also uses
  C++17 or newer (`CLANG_CXX_LANGUAGE_STANDARD` in Xcode, or
  `cxxLanguageStandard` if you declare C++ settings on your target).
and get back a parsed document, repaired as needed:

```cpp
#include "JSONTokenizer.h"
#include "JSONValue.h"
#include "Streams.h"

using namespace resilientjson::json;
using namespace resilientjson::streams;

FILE *f = fopen("config.json", "rb");
FileInputStream file(f);            // owns and closes the FILE
BufferedInputStream buffered(file); // borrows the FileInputStream

// Even if the file is malformed, this returns the best document
// the parser could recover — or nullptr if nothing was salvageable.
std::shared_ptr<const JSONNode> doc = JSONTokenizer(buffered);

JSONValue config(doc);
std::string name = config.get("name").asString("unknown");
int64_t     port = config.get("server").get("port").asInteger(8080);
```

From Swift, the same call works directly on a string:

```swift
import ResilientJSON
import CxxStdlib

let text = try String(contentsOfFile: "config.json", encoding: .utf8)
let doc = resilientjson.json.JSONTokenizer(std.string(text))
let config = resilientjson.json.JSONValue(doc)
print(String(config.get("name").asString("unknown")))
```

Malformed input like `{"name": "woody", "port": 8080,}` — note the
trailing comma — parses to the expected document; the parser records a
warning instead of failing. Wiring a `JSONParser` explicitly (instead of
using `JSONTokenizer`) exposes the full list of repairs. See
[PARSER.md](PARSER.md) for the details.

## Writing JSON

`JSONBuilder` constructs a document as one fluent chain; `JSONToString`
serializes it, compactly or pretty-printed:

```cpp
#include "JSONBuilder.h"
#include "JSONStringify.h"

using namespace resilientjson::json;

JSONBuilder builder;
builder.object()
    .put("name", std::string("woody"))
    .put("age", 42)
    .put("active", true)
    .putNull("pet")
    .key("tags")
    .array()
        .value(std::string("swift"))
        .value(std::string("json"))
        .end()
    .end();

std::string compact = JSONToString(builder.build(), 0);
// {"active":true,"age":42,"name":"woody","pet":null,"tags":["swift","json"]}
```

The builder rejects malformed constructions (a key outside an object, an
unclosed container) by throwing, so a successful build is always
well-formed. The fluent API is C++-only; the recommended pattern for Swift
callers is a thin C++ shim — see [WRITING.md](WRITING.md).

## Documentation

| Document | Contents |
| --- | --- |
| [DOC.md](DOC.md) | Full API reference: the DOM, parser, tokenizer, builder, stringifier, streams, and error plumbing — including the complete recovery semantics. |
| [PARSER.md](PARSER.md) | Parsing guide: a complete worked example, error inspection, recovery behavior, event-driven parsing, and Swift usage. |
| [WRITING.md](WRITING.md) | Generation guide: building documents with `JSONBuilder`, serializing with `JSONToString`, round-tripping, and Swift usage. |

## License

ResilientJSON is available under the BSD 2-Clause License. See
[LICENSE](LICENSE) for the full text.
