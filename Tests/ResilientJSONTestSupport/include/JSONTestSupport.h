/**
 * @file JSONTestSupport.h
 * @brief Swift-facing entry points for the C++ side of the ResilientJSON tests.
 *
 * Swift's C++ interoperability cannot express several things these tests need:
 * upcasts between the stream classes, downcasts across the JSONNode hierarchy,
 * construction of a JSONLexer over a stream, or the fluent JSONBuilder
 * interface. The functions here do that work in C++ and hand back values
 * Swift can assert on directly: strings, booleans, and shared pointers to
 * JSONNode roots.
 */

#ifndef JSONTESTSUPPORT_H
#define JSONTESTSUPPORT_H

#include <memory>
#include <string>

namespace resilientjson::json {

class JSONNode;
class JSONNumber;

}

namespace resilientjson::json::test {

/****************************************************************************/
/*	Parsing: the SAX extension point and error reporting                    */
/****************************************************************************/

/**
 * @brief Parses JSON text through a JSONParserCore subclass and returns the
 * SAX event trace, one event per line (for example "startObject" or
 * "integer:42"), followed by a final line "parseResult:ok" or
 * "parseResult:failed" reporting what the subclass's parse invocation
 * returned.
 */
std::string		parseEventLog(const std::string &json);

/**
 * @brief Parses JSON text and returns one line per recorded error, each
 * formatted "ErrorType:line", with ":context" appended when the error
 * carries context (for example "UnexpectedToken:1:}").
 */
std::string		parseErrorLog(const std::string &json);

/**
 * @brief True when parsing the text produced no root node at all.
 */
bool			parseFails(const std::string &json);

/**
 * @brief Runs the JSONLexer directly over the text and returns one line per
 * token: "String:<value>", "Token:<value>", "Number:<value>", "char:<c>",
 * ending with "eof".
 */
std::string		lexTokenTrace(const std::string &json);

/****************************************************************************/
/*	Generation: JSONBuilder scenarios                                       */
/****************************************************************************/

/**
 * @brief Builder misuses that must be rejected, used by captureBuilderError.
 */
enum class BuilderViolation
{
	keyOutsideObject,			///< key() while the stack top is an array
	missingKeyInObject,			///< value() inside an object with no pending key
	multipleKeys,				///< key() twice without an intervening value
	missingValueAfterKey,		///< end() while a key is still pending
	endWithEmptyStack,			///< end() with nothing open
	unbalancedInsert,			///< a second top-level value
	unclosedContainer,			///< build() with a container still open
};

/**
 * @brief Runs the given builder misuse and returns the message of the
 * std::runtime_error it raises, or "no error" if it does not raise.
 */
std::string		captureBuilderError(BuilderViolation violation);

/**
 * @brief Builds a flat object holding one value of each kind: string,
 * integer, real, boolean, and null, plus one key/value pair written in the
 * longhand key()/value() style.
 */
std::shared_ptr<const JSONNode>
				buildFlatObject();

/**
 * @brief Builds nested objects and arrays: an object holding an array of
 * mixed values (including a nested object) and an object holding metadata.
 */
std::shared_ptr<const JSONNode>
				buildNestedStructure();

/**
 * @brief Reports the JSON text produced by put() called with a string
 * literal. Characterizes a current trap: the literal converts to bool
 * (pointer-to-boolean conversion beats the user-defined conversion to
 * std::string), so the stored value is true rather than the string.
 */
std::string		builderStringLiteralPutJSON();

/**
 * @brief Reports JSONBuilder::toString() on a small object, which
 * stringifies the built node with the default indent.
 */
std::string		builderToStringDefault();

/**
 * @brief Reports the JSONNumber's type as "integer", "real", or "boolean".
 */
std::string		describeNumber(const JSONNumber &number);

/****************************************************************************/
/*	Streams and error records                                                */
/****************************************************************************/

/**
 * @brief Reads lines from the text through readLine, one per line, then a
 * final line reporting how reading stopped: "EOF" or "ERROR:<code>".
 */
std::string		readLineReport(const std::string &input);

/**
 * @brief Reads the data through a BufferedInputStream in chunks of
 * chunkSize bytes and returns "n1,n2,...|eof=0|1" listing the size of each
 * chunk read before the end of the data.
 */
std::string		bufferedChunkReport(const std::string &data, size_t chunkSize);

/**
 * @brief Exercises push-back on a BufferedInputStream: pushes 'A', 'B', 'C'
 * and reads them back, then fills the push-back stack and attempts one
 * push too many, then resets the stream, then drains pushed-back bytes
 * through read(). Returns a report of the form
 * "readBack=CBA|accepted=8|overflow=<message>|afterReset=<c>|drained=CBA|eof=0|1".
 */
std::string		bufferedPushBackReport();

/**
 * @brief Reads the whole file at 'path' through a FileInputStream wrapped
 * in a BufferedInputStream; returns the contents plus "|eof=0|1".
 */
std::string		readFileReport(const std::string &path);

/**
 * @brief Describes an EOF error record carrying the given POSIX code.
 */
std::string		posixErrorDescription(int posixCode);

/**
 * @brief Describes an SSL error record carrying the given SSL code.
 */
std::string		sslErrorDescription(int sslCode);

/**
 * @brief Returns one line per Error code (in enum order) describing it the
 * way ErrorRecord::toString does.
 */
std::string		allErrorDescriptions();

}

#endif /* JSONTESTSUPPORT_H */
