/**
 * Generating JSON: the JSONToString formatter and the JSONBuilder
 * construction API, including the misuses the builder rejects.
 */

import Testing
import ResilientJSON
import ResilientJSONTestSupport

@Suite("Formatting JSON with JSONToString")
struct JSONStringifyTests {

    @Test("compact output lands on one line with keys in sort order")
    func compact() {
        let doc = resilientjson.json.JSONTokenizer("{\"b\": 1, \"a\": \"x\"}")
        #expect(String(resilientjson.json.JSONToString(doc, 0)) == "{\"a\":\"x\",\"b\":1}")
    }

    @Test("pretty output indents nested structures")
    func pretty() {
        let doc = resilientjson.json.JSONTokenizer("{\"b\": [1, {\"a\": null}], \"a\": true}")
        //
        // {
        //   "a": true,
        //   "b": [
        //     1,
        //     {
        //       "a": null
        //     }
        //   ]
        // }
        //
        #expect(String(resilientjson.json.JSONToString(doc, 2))
                == "{\n  \"a\": true,\n  \"b\": [\n    1,\n    {\n      \"a\": null\n    }\n  ]\n}")
    }

    @Test("the default indent is four spaces")
    func defaultIndent() {
        let doc = resilientjson.json.JSONTokenizer("{\"a\": 1}")
        #expect(String(resilientjson.json.JSONToString(doc)) == "{\n    \"a\": 1\n}")
    }

    @Test("strings are escaped: quotes, backslashes, controls, and non-ASCII")
    func escaping() {
        // A string holding a quote, a backslash, a newline, and a control
        // character comes back escaped.
        let doc = resilientjson.json.JSONTokenizer("{\"s\": \"a\\\"b\\\\c\\n\\u0001\"}")
        #expect(String(resilientjson.json.JSONToString(doc, 0)) == "{\"s\":\"a\\\"b\\\\c\\n\\u0001\"}")

        // DEL is escaped; non-ASCII UTF-8 is re-escaped as \uXXXX.
        let del = resilientjson.json.JSONTokenizer("\"\\u007f\"")
        #expect(String(resilientjson.json.JSONToString(del, 0)) == "\"\\u007f\"")
        let eacute = resilientjson.json.JSONTokenizer("\"\\u00e9\"")
        #expect(String(resilientjson.json.JSONToString(eacute, 0)) == "\"\\u00e9\"")

        // Backspace, form feed, and carriage return re-escape to their
        // short forms; a three-byte UTF-8 character re-escapes to \uXXXX.
        let controls = resilientjson.json.JSONTokenizer("{\"s\": \"a\\bb\\fc\\rd\"}")
        #expect(String(resilientjson.json.JSONToString(controls, 0)) == "{\"s\":\"a\\bb\\fc\\rd\"}")
        let cjk = resilientjson.json.JSONTokenizer("\"\\u4e2d\"")
        #expect(String(resilientjson.json.JSONToString(cjk, 0)) == "\"\\u4e2d\"")
    }

    @Test("numbers, booleans, and null format canonically")
    func primitives() {
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer("42"), 0)) == "42")
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer("2.5"), 0)) == "2.500000")
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer("true"), 0)) == "true")
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer("null"), 0)) == "null")
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer("\"42\""), 0)) == "\"42\"")
    }

    @Test("empty containers stay compact; pretty objects get a blank line")
    func emptyContainers() {
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer("{}"), 0)) == "{}")
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer("[]"), 0)) == "[]")

        // Pretty printing an empty object emits "{", a blank line, then "}";
        // arrays special-case emptiness and stay on one line. This pins the
        // current behavior, asymmetry and all.
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer("{}"), 4)) == "{\n\n}")
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer("[]"), 4)) == "[]")
    }

    @Test("a missing root serializes to the empty string; a null root to null")
    func nullRoots() {
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer(""), 0)) == "")
        #expect(String(resilientjson.json.JSONToString(resilientjson.json.JSONTokenizer("null"), 0)) == "null")
    }
}

/** One builder misuse paired with the message it must raise. */
struct ViolationCase: CustomStringConvertible {
    var description: String { name }

    let name: String
    let violation: resilientjson.json.test.BuilderViolation
    let expectedMessage: String
}

@Suite("Building JSON with JSONBuilder")
struct JSONBuilderTests {

    @Test("a flat object holds one value of each kind")
    func flatObject() {
        let node = resilientjson.json.test.buildFlatObject()
        let value = resilientjson.json.JSONValue(node)

        #expect(String(value.get("name").asString("")) == "woody")
        #expect(value.get("age").asInteger(-1) == 42)
        #expect(value.get("score").asReal(0) == 9.5)
        #expect(value.get("active").asBoolean(false))
        #expect(value.get("pet").isNull())
        #expect(String(value.get("nick").asString("")) == "wb")

        #expect(String(resilientjson.json.JSONToString(node, 0))
                == "{\"active\":true,\"age\":42,\"name\":\"woody\",\"nick\":\"wb\",\"pet\":null,\"score\":9.500000}")
        #expect(String(resilientjson.json.JSONToString(node, 4))
                == "{\n    \"active\": true,\n    \"age\": 42,\n    \"name\": \"woody\",\n    \"nick\": \"wb\",\n    \"pet\": null,\n    \"score\": 9.500000\n}")
    }

    @Test("nested objects and arrays build the intended tree")
    func nestedStructure() {
        let node = resilientjson.json.test.buildNestedStructure()
        let value = resilientjson.json.JSONValue(node)

        #expect(value.get("list").size() == 5)
        #expect(value.get("list").get(0).asInteger(-1) == 1)
        #expect(String(value.get("list").get(1).asString("")) == "two")
        #expect(!value.get("list").get(2).asBoolean(true))
        #expect(value.get("list").get(3).isNull())
        #expect(value.get("list").get(4).get("deep").asInteger(0) == -7)
        #expect(value.get("list").get(4).get("ratio").asReal(0) == 0.25)
        #expect(value.get("meta").get("version").asInteger(-1) == 2)
        #expect(!value.get("meta").get("beta").asBoolean(true))

        #expect(String(resilientjson.json.JSONToString(node, 0))
                == "{\"list\":[1,\"two\",false,null,{\"deep\":-7,\"ratio\":0.250000}],\"meta\":{\"beta\":false,\"version\":2}}")
    }

    @Test("the builder rejects every malformed construction", arguments: [
        ViolationCase(name: "key() outside an object",
                      violation: .keyOutsideObject,
                      expectedMessage: "Key must be in object"),
        ViolationCase(name: "value() with no pending key",
                      violation: .missingKeyInObject,
                      expectedMessage: "Missing key"),
        ViolationCase(name: "two key() calls in a row",
                      violation: .multipleKeys,
                      expectedMessage: "Multiple key declarations"),
        ViolationCase(name: "end() while a key is pending",
                      violation: .missingValueAfterKey,
                      expectedMessage: "Key must be followed by value"),
        ViolationCase(name: "end() with nothing open",
                      violation: .endWithEmptyStack,
                      expectedMessage: "Unbalanced end"),
        ViolationCase(name: "a second top-level value",
                      violation: .unbalancedInsert,
                      expectedMessage: "Unbalanced Insert"),
        ViolationCase(name: "build() with a container still open",
                      violation: .unclosedContainer,
                      expectedMessage: "Unclosed object or array"),
    ])
    func builderRejections(_ testCase: ViolationCase) {
        #expect(String(resilientjson.json.test.captureBuilderError(testCase.violation))
                == testCase.expectedMessage)
    }

    @Test("constant string binds correctly")
    func stringLiteralPutTrap() {
        // Characterization: put("k", "v") with a const char* literal converts
        // to bool (pointer-to-boolean conversion beats the user-defined
        // conversion to std::string), so the stored value is true, not "v".
        #expect(String(resilientjson.json.test.builderStringLiteralPutJSON()) == "{\"k\":\"v\"}")
    }

    @Test("toString stringifies the built node with the default indent")
    func toStringDefault() {
        #expect(String(resilientjson.json.test.builderToStringDefault()) == "{\n    \"a\": 1\n}")
    }

    @Test("built JSON round-trips through the parser unchanged")
    func roundTrip() {
        let built = resilientjson.json.test.buildNestedStructure()
        let text = resilientjson.json.JSONToString(built, 0)
        let reparsed = resilientjson.json.JSONTokenizer(text)
        #expect(String(resilientjson.json.JSONToString(reparsed, 0)) == String(text))
    }
}
