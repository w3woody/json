/**
 * The input-stream plumbing under the parser: readLine semantics, buffered
 * reads, push-back behavior, file streams, and the error record format.
 */

import Foundation
import Testing
import CxxStdlib
import ResilientJSON
import ResilientJSONTestSupport

@Suite("Input streams")
struct StreamTests {

    @Test("readLine splits on LF, CRLF, and CR")
    func lineSeparators() {
        #expect(String(resilientjson.json.test.readLineReport("line1\nline2\r\nline3\r"))
                == "line1\nline2\nline3\nEOF\n")
    }

    @Test("an unterminated final line is reported as EOF and its bytes are lost")
    func unterminatedFinalLine() {
        // Characterization: readLine treats an unterminated line as an EOF
        // error, discarding the partial content.
        #expect(String(resilientjson.json.test.readLineReport("first\nsecond"))
                == "first\nEOF\n")
        #expect(String(resilientjson.json.test.readLineReport("only")) == "EOF\n")
        #expect(String(resilientjson.json.test.readLineReport("")) == "EOF\n")
    }

    @Test("empty lines are preserved")
    func emptyLines() {
        // The "b" has no terminator, so it is lost with the final line.
        #expect(String(resilientjson.json.test.readLineReport("a\n\nb")) == "a\n\nEOF\n")
        // A lone CR terminates an empty line.
        #expect(String(resilientjson.json.test.readLineReport("a\r\rb")) == "a\n\nEOF\n")
    }

    @Test("buffered reads hand back chunks until the data ends")
    func bufferedChunks() {
        // Small chunks exercise the internal buffer path; the final partial
        // chunk still comes back even though the stream ends inside it.
        #expect(String(resilientjson.json.test.bufferedChunkReport("abcdefghij", 3))
                == "3,3,3,1|eof=1")

        // One read larger than the buffer goes straight to the underlying
        // stream; a chunk larger than the data still ends at the data.
        let big = String(repeating: "x", count: 5000)
        #expect(String(resilientjson.json.test.bufferedChunkReport(std.string(big), 5000))
                == "5000|eof=1")
        #expect(String(resilientjson.json.test.bufferedChunkReport("hello", 6000)) == "5|eof=1")
        #expect(String(resilientjson.json.test.bufferedChunkReport("hello", 4096)) == "5|eof=1")

        // Empty data ends immediately.
        #expect(String(resilientjson.json.test.bufferedChunkReport("", 8)) == "|eof=1")
    }

    @Test("push-back unwinds LIFO, overflows at eight bytes, and reset clears state")
    func pushBack() {
        // 'A','B','C' read back as C,B,A; the stack accepts 8 more pushes
        // and rejects the ninth; after reset(), the next byte comes from the
        // underlying stream ("ignored" -> 'i'); drained bytes come back
        // through read() as well.
        #expect(String(resilientjson.json.test.bufferedPushBackReport())
                == "readBack=CBA|accepted=8|overflow=Overflow in push back stream buffer|afterReset=i|drained=CBA|eof=0")
    }

    @Test("a file stream reads through the buffer to EOF")
    func fileStream() throws {
        let path = NSTemporaryDirectory() + "resilientjson-stream-test.txt"
        try "hello streams".write(toFile: path, atomically: true, encoding: .utf8)
        defer { try? FileManager.default.removeItem(atPath: path) }

        #expect(String(resilientjson.json.test.readFileReport(std.string(path)))
                == "hello streams|eof=1")
    }
}

@Suite("Error records")
struct ErrorRecordTests {

    @Test("every error code has a description")
    func descriptions() {
        let lines = String(resilientjson.json.test.allErrorDescriptions()).split(separator: "\n")
        #expect(lines.count == 24)
        #expect(lines[0] == "Success (And you should not see this.)")
        #expect(lines[1] == "EOF")
        #expect(lines[2] == "Unimplemented")
        #expect(lines[3] == "Overflow in push back stream buffer")
        #expect(lines[23] == "Ollama cannot remove model: model not found")
    }

    @Test("POSIX error codes are appended to the description")
    func posixSuffix() {
        #expect(String(resilientjson.json.test.posixErrorDescription(2))
                == "EOF: POSIX error code 2")
    }

    @Test("SSL error codes are appended to the description")
    func sslSuffix() {
        #expect(String(resilientjson.json.test.sslErrorDescription(7))
                == "OpenSSL function SSL_new failed: SSL error code 7")
    }
}
