/**
 * Recovery from malformed JSON: the warnings the parser records while it
 * patches up a broken document, the errors that stop it cold, and the
 * partial results it returns in between.
 */

import Testing
import CxxStdlib
import ResilientJSON
import ResilientJSONTestSupport

/**
 * One malformed input paired with the errors it must produce and the JSON
 * the parser recovers (re-serialized compactly).
 */
struct RecoveryCase: CustomStringConvertible {
    var description: String { input }

    let input: String
    let expectedErrors: String
    let expectedJSON: String
}

@Suite("Recovering from malformed JSON")
struct JSONRecoveryTests {

    @Test("warnings are recorded and the rest of the document still parses", arguments: [
        RecoveryCase(input: "{\"a\": 1,}",
                     expectedErrors: "CloseObjAfterComma:1\n",
                     expectedJSON: "{\"a\":1}"),
        RecoveryCase(input: "[1, 2,]",
                     expectedErrors: "CloseArrayAfterComma:1\n",
                     expectedJSON: "[1,2]"),
        RecoveryCase(input: "{\"a\" 1}",
                     expectedErrors: "ObjMissingColon:1\n",
                     expectedJSON: "{\"a\":1}"),
        RecoveryCase(input: "{\"a\": 1 \"b\": 2}",
                     expectedErrors: "ObjMissingComma:1\n",
                     expectedJSON: "{\"a\":1,\"b\":2}"),
        RecoveryCase(input: "[1 2]",
                     expectedErrors: "ArrayMissingComma:1\n",
                     expectedJSON: "[1,2]"),
        RecoveryCase(input: "{a: 1}",
                     expectedErrors: "ObjKeyNotString:1\n",
                     expectedJSON: "{\"a\":1}"),
        RecoveryCase(input: "{\"a\": [1}}",
                     expectedErrors: "CloseObjNotArray:1\n",
                     expectedJSON: "{\"a\":[1]}"),
        RecoveryCase(input: "[1}",
                     expectedErrors: "CloseObjNotArray:1\n",
                     expectedJSON: "[1]"),
        RecoveryCase(input: "{\"a\": 1]}",
                     expectedErrors: "CloseArrayNotObj:1\n",
                     expectedJSON: "{\"a\":1}"),
        RecoveryCase(input: "{\"a\": \"abc",
                     expectedErrors: "UnexpectedEOF:1\n",
                     expectedJSON: "{\"a\":\"abc\"}"),
        RecoveryCase(input: "{\"a\": 1",
                     expectedErrors: "UnexpectedEOF:1\n",
                     expectedJSON: "{\"a\":1}"),
        RecoveryCase(input: "{\"a\": [1,], \"b\": 2}",
                     expectedErrors: "CloseArrayAfterComma:1\n",
                     expectedJSON: "{\"a\":[1],\"b\":2}"),
    ])
    func recoveredInputs(_ testCase: RecoveryCase) throws {
        #expect(String(resilientjson.json.test.parseErrorLog(std.string(testCase.input)))
                == testCase.expectedErrors)
        #expect(String(try parsedValue(testCase.input).asJSONString("")) == testCase.expectedJSON)
    }

    @Test("several errors accumulate in the order they are seen")
    func multipleErrors() throws {
        // A missing colon and a trailing comma in the same object.
        #expect(String(resilientjson.json.test.parseErrorLog("{\"a\" 1,}"))
                == "ObjMissingColon:1\nCloseObjAfterComma:1\n")
        #expect(String(try parsedValue("{\"a\" 1,}").asJSONString("")) == "{\"a\":1}")
    }

    @Test("errors report the line they occurred on")
    func errorLines() throws {
        #expect(String(resilientjson.json.test.parseErrorLog("{\n\"a\" 1\n}"))
                == "ObjMissingColon:2\n")
    }

    @Test("a skipped token is reported with the token as context")
    func tokenContext() throws {
        // The stray comma in the array is skipped, reported, and parsing
        // continues with the values that follow it.
        #expect(String(resilientjson.json.test.parseErrorLog("[1,,2]"))
                == "UnexpectedToken:1:,\n")
        #expect(String(try parsedValue("[1,,2]").asJSONString("")) == "[1,2]")
    }

    @Test("a key whose value never arrives still closes its container")
    func missingValue() throws {
        #expect(String(try parsedValue("{\"a\": }").asJSONString("")) == "{}")
        #expect(String(resilientjson.json.test.parseErrorLog("{\"a\": }"))
                == "UnexpectedToken:1:}\nUnexpectedEOF:1\nUnexpectedEOF:1\n")
    }

    @Test("inputs with no deliverable root produce no document at all")
    func unrecoverableInputs() {
        for input in ["", "   ", "foo", "}", "]", "bar baz"] {
            #expect(resilientjson.json.test.parseFails(std.string(input)),
                    "expected parsing to fail for: \(input)")
        }
    }

    @Test("an unclosed container yields whatever was gathered so far")
    func partialResults() throws {
        #expect(String(try parsedValue("{").asJSONString("")) == "{}")
        #expect(String(try parsedValue("[").asJSONString("")) == "[]")
        #expect(String(try parsedValue("{\"a\":").asJSONString("")) == "{}")
    }

    @Test("content trailing the root value is ignored")
    func trailingContent() throws {
        #expect(!resilientjson.json.test.parseFails(std.string("{\"a\": 1}}")))
        #expect(String(try parsedValue("{\"a\": 1}}").asJSONString("")) == "{\"a\":1}")

        // The first top-level value wins; the rest of the stream is unread.
        #expect(try parsedValue("1 2").asInteger(-1) == 1)
    }
}
