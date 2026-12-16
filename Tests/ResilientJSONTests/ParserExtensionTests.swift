/**
 * Extending the parser: the SAX event contract seen by a JSONParserCore
 * subclass (EventRecorderParser, defined in the C++ test support target),
 * and the raw token stream produced by JSONLexer.
 */

import Testing
import CxxStdlib
import ResilientJSON
import ResilientJSONTestSupport

/** One input paired with the exact SAX event log the recorder must produce. */
struct EventCase: CustomStringConvertible {
    var description: String { input }

    let input: String
    let expectedLog: String
}

@Suite("Extending JSONParserCore (SAX events)")
struct ParserExtensionTests {

    @Test("the recorder sees every callback in document order", arguments: [
        EventCase(input: "{\"a\": [1, true, null, \"s\", 2.5]}",
                  expectedLog: "startObject\nobjectKey:a\nstartArray\ninteger:1\nboolean:true\nnull\nstring:s\nreal:2.500000\nendArray\nendObject\nparseResult:ok\n"),
        EventCase(input: "{\"x\": {\"y\": 1}}",
                  expectedLog: "startObject\nobjectKey:x\nstartObject\nobjectKey:y\ninteger:1\nendObject\nendObject\nparseResult:ok\n"),
        EventCase(input: "[[], [1]]",
                  expectedLog: "startArray\nstartArray\nendArray\nstartArray\ninteger:1\nendArray\nendArray\nparseResult:ok\n"),
        EventCase(input: "{}",
                  expectedLog: "startObject\nendObject\nparseResult:ok\n"),
        EventCase(input: "[]",
                  expectedLog: "startArray\nendArray\nparseResult:ok\n"),
        EventCase(input: "42",
                  expectedLog: "integer:42\nparseResult:ok\n"),
        EventCase(input: "-7",
                  expectedLog: "integer:-7\nparseResult:ok\n"),
        EventCase(input: "\"s\"",
                  expectedLog: "string:s\nparseResult:ok\n"),
        EventCase(input: "true",
                  expectedLog: "boolean:true\nparseResult:ok\n"),
        EventCase(input: "false",
                  expectedLog: "boolean:false\nparseResult:ok\n"),
        EventCase(input: "null",
                  expectedLog: "null\nparseResult:ok\n"),
        // Recovered malformed input still produces its full event stream.
        EventCase(input: "{\"a\":1,}",
                  expectedLog: "startObject\nobjectKey:a\ninteger:1\nendObject\nparseResult:ok\n"),
        // Inputs with no deliverable root produce no events at all.
        EventCase(input: "foo",
                  expectedLog: "parseResult:failed\n"),
        EventCase(input: "",
                  expectedLog: "parseResult:failed\n"),
        EventCase(input: "}",
                  expectedLog: "parseResult:failed\n"),
    ])
    func eventLogs(_ testCase: EventCase) {
        #expect(String(resilientjson.json.test.parseEventLog(std.string(testCase.input)))
                == testCase.expectedLog)
    }
}

/** One input paired with the exact token trace JSONLexer must produce. */
struct LexerCase: CustomStringConvertible {
    var description: String { input }

    let input: String
    let expectedTrace: String
}

@Suite("Tokenizing with JSONLexer")
struct JSONLexerTests {

    @Test("token streams", arguments: [
        LexerCase(input: "[1, \"hi\", true, null, 2.5, -3]",
                  expectedTrace: "char:[\nNumber:1\nchar:,\nString:hi\nchar:,\nToken:true\nchar:,\nToken:null\nchar:,\nNumber:2.5\nchar:,\nNumber:-3\nchar:]\neof\n"),
        LexerCase(input: " { } ",
                  expectedTrace: "char:{\nchar:}\neof\n"),
        LexerCase(input: "\t\n 42",
                  expectedTrace: "Number:42\neof\n"),
        LexerCase(input: "\"\\u0041\"",
                  expectedTrace: "String:A\neof\n"),
        LexerCase(input: "\"a\\\\b\"",
                  expectedTrace: "String:a\\b\neof\n"),
        LexerCase(input: "\"a\\\"b\"",
                  expectedTrace: "String:a\"b\neof\n"),
        LexerCase(input: "truex",
                  expectedTrace: "Token:truex\neof\n"),
        LexerCase(input: "true",
                  expectedTrace: "Token:true\neof\n"),
        // A minus sign not followed by a digit is its own token.
        LexerCase(input: "[-x]",
                  expectedTrace: "char:[\nchar:-\nToken:x\nchar:]\neof\n"),
        LexerCase(input: "1.5e-3",
                  expectedTrace: "Number:1.5e-3\neof\n"),
        // An unterminated string still yields what was gathered.
        LexerCase(input: "\"unterminated",
                  expectedTrace: "String:unterminated\neof\n"),
    ])
    func tokenTraces(_ testCase: LexerCase) {
        #expect(String(resilientjson.json.test.lexTokenTrace(std.string(testCase.input)))
                == testCase.expectedTrace)
    }
}
