/**
 * Parsing well-formed JSON into the DOM, and reading the DOM back out
 * through JSONValue and the JSONNumber conversions.
 */

import Testing
import ResilientJSON
import ResilientJSONTestSupport

@Suite("Parsing valid JSON")
struct JSONParsingTests {

    @Test("root scalars parse to the expected primitive")
    func rootScalars() throws {
        let null = try parsedValue("null")
        #expect(null.isNull())

        #expect(try parsedValue("true").asBoolean(false))
        #expect(!(try parsedValue("false").asBoolean(true)))

        #expect(try parsedValue("42").asInteger(-1) == 42)
        #expect(try parsedValue("-7").asInteger(1) == -7)
        #expect(try parsedValue("3.5").asReal(0) == 3.5)
        #expect(String(try parsedValue("\"hello\"").asString("")) == "hello")
    }

    @Test("objects nest and look up by key")
    func objectNesting() throws {
        let doc = try parsedValue("""
            {
                "name": "woody",
                "address": { "city": "Seattle", "zip": 98001 },
                "tags": ["a", "b"]
            }
            """)

        #expect(String(doc.get("name").asString("")) == "woody")
        #expect(String(doc.get("address").get("city").asString("")) == "Seattle")
        #expect(doc.get("address").get("zip").asInteger(-1) == 98001)
        #expect(String(doc.get("tags").get(1).asString("")) == "b")
    }

    @Test("arrays index from zero and report their size")
    func arrayIndexing() throws {
        let doc = try parsedValue("[10, 20, 30]")
        #expect(doc.size() == 3)
        #expect(doc.get(0).asInteger(-1) == 10)
        #expect(doc.get(2).asInteger(-1) == 30)
    }

    @Test("empty containers parse without error")
    func emptyContainers() throws {
        let obj = try parsedValue("{}")
        #expect(obj.get("anything").isEmpty())

        let arr = try parsedValue("[]")
        #expect(arr.size() == 0)
    }

    @Test("string escapes decode to their runtime characters")
    func stringEscapes() throws {
        #expect(String(try parsedValue("\"a\\nb\"").asString("")) == "a\nb")
        #expect(String(try parsedValue("\"a\\tb\"").asString("")) == "a\tb")
        #expect(String(try parsedValue("\"a\\\\b\"").asString("")) == "a\\b")
        #expect(String(try parsedValue("\"a\\\"b\"").asString("")) == "a\"b")

        // \u escapes are converted to UTF-8 by the lexer, in either hex case.
        #expect(String(try parsedValue("\"\\u0041\"").asString("")) == "A")
        #expect(String(try parsedValue("\"\\u00e9\"").asString("")) == "é")
        #expect(String(try parsedValue("\"\\u00E9\"").asString("")) == "é")
    }

    @Test("a missing key or out-of-range index yields an empty value")
    func missingLookups() throws {
        let doc = try parsedValue("{\"a\": [1, 2]}")
        #expect(doc.get("missing").isEmpty())
        #expect(doc.get("a").get(9).isEmpty())
    }

    @Test("whitespace and newlines between tokens are ignored")
    func whitespaceTolerance() throws {
        let doc = try parsedValue("""
            {
                "a"  :   1 ,
                "b"  :   [ 1 , 2 ]
            }
            """)
        #expect(doc.get("a").asInteger(-1) == 1)
        #expect(doc.get("b").size() == 2)
    }

    @Test("when a key repeats, the last value wins")
    func duplicateKeys() throws {
        #expect(try parsedValue("{\"a\": 1, \"a\": 2}").get("a").asInteger(-1) == 2)
    }
}

@Suite("JSONValue accessors")
struct JSONValueAccessorTests {

    @Test("primitive accessors coerce across types")
    func primitiveCoercion() throws {
        // An integer reads back as a real and as a non-empty boolean.
        let num = try parsedValue("42")
        #expect(num.asReal(0) == 42)
        #expect(num.asBoolean(false))
        #expect(String(num.asString("")) == "42")

        // A real truncates toward zero when read as an integer.
        #expect(try parsedValue("3.9").asInteger(-1) == 3)

        // A boolean reads as 1/0 and as "true"/"false".
        #expect(try parsedValue("true").asInteger(-1) == 1)
        #expect(try parsedValue("false").asInteger(1) == 0)
        #expect(String(try parsedValue("true").asString("")) == "true")
    }

    @Test("accessors on the wrong type return the supplied default")
    func defaultsOnMismatch() throws {
        let str = try parsedValue("\"text\"")
        #expect(str.asInteger(99) == 99)
        #expect(str.asReal(1.5) == 1.5)

        // asString falls back for null, objects, and arrays; numbers and
        // booleans coerce to their text instead.
        #expect(String(try parsedValue("null").asString("fallback")) == "fallback")
        #expect(String(try parsedValue("{}").asString("fallback")) == "fallback")
        #expect(String(try parsedValue("[]").asString("fallback")) == "fallback")
        #expect(String(try parsedValue("7").asString("fallback")) == "7")
    }

    @Test("asJSONString re-serializes the node as JSON text")
    func jsonStringRoundTrip() throws {
        #expect(String(try parsedValue("\"hi\"").asJSONString("")) == "\"hi\"")
        #expect(String(try parsedValue("7").asJSONString("")) == "7")
        #expect(String(try parsedValue("null").asJSONString("")) == "null")

        // A string comes back quoted and escaped, unlike asString.
        #expect(String(try parsedValue("\"a\\\"b\"").asJSONString("")) == "\"a\\\"b\"")
    }

    @Test("isEmpty and isNull distinguish null from absent")
    func nullVersusEmpty() throws {
        let null = try parsedValue("null")
        #expect(!null.isEmpty())
        #expect(null.isNull())

        let missing = try parsedValue("{}").get("nope")
        #expect(missing.isEmpty())
        #expect(!missing.isNull())
    }
}

@Suite("JSONNumber conversions")
struct JSONNumberTests {

    @Test("each constructor records its type")
    func typeTracking() {
        #expect(String(resilientjson.json.test.describeNumber(resilientjson.json.JSONNumber(Int64(5)))) == "integer")
        #expect(String(resilientjson.json.test.describeNumber(resilientjson.json.JSONNumber(2.5))) == "real")
        #expect(String(resilientjson.json.test.describeNumber(resilientjson.json.JSONNumber(true))) == "boolean")
        #expect(String(resilientjson.json.test.describeNumber(resilientjson.json.JSONNumber(false))) == "boolean")
    }

    @Test("intValue, realValue, and boolValue cross-convert")
    func crossConversion() {
        let integer = resilientjson.json.JSONNumber(Int64(5))
        #expect(integer.realValue() == 5)
        #expect(integer.boolValue())

        let real = resilientjson.json.JSONNumber(2.5)
        #expect(real.intValue() == 2)
        #expect(real.boolValue())

        #expect(!resilientjson.json.JSONNumber(Int64(0)).boolValue())

        let flag = resilientjson.json.JSONNumber(true)
        #expect(flag.intValue() == 1)
        #expect(flag.realValue() == 1)
    }

    @Test("stringValue formats each type")
    func stringFormatting() {
        #expect(String(resilientjson.json.JSONNumber(Int64(5)).stringValue()) == "5")
        #expect(String(resilientjson.json.JSONNumber(2.5).stringValue()) == "2.500000")
        #expect(String(resilientjson.json.JSONNumber(true).stringValue()) == "true")
        #expect(String(resilientjson.json.JSONNumber(false).stringValue()) == "false")
    }
}
