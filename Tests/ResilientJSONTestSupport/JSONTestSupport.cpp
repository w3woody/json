/**
 * @file JSONTestSupport.cpp
 * @brief Implementations for the Swift-facing test support functions.
 *
 * The interesting piece here is EventRecorderParser: a JSONParserCore
 * subclass that records every SAX callback as text. Subclassing the core
 * parser and invoking the protected parseFile() through a public method of
 * the subclass is the extension pattern the library documents, and these
 * tests exist to pin its behavior.
 */

#include "JSONTestSupport.h"

#include <cstdio>
#include <stdexcept>
#include <vector>

#include "JSONBuilder.h"
#include "JSONData.h"
#include "JSONLexer.h"
#include "JSONParser.h"
#include "JSONStringify.h"
#include "JSONTokenizer.h"
#include "Streams.h"

using codeagent::error::Error;
using codeagent::error::ErrorRecord;
using codeagent::streams::BufferedInputStream;
using codeagent::streams::FileInputStream;
using codeagent::streams::StringInputStream;

namespace codeagent::json::test {

/****************************************************************************/
/*	Parsing: the SAX extension point and error reporting                    */
/****************************************************************************/

namespace {

/**
 *	A JSONParserCore subclass that records every SAX callback as text.
 *
 *	Note the extension pattern: subclass the core, override the callbacks,
 *	and expose the protected parseFile() through runParse().
 */
class EventRecorderParser final : public JSONParserCore
{
public:
	explicit			EventRecorderParser(JSONLexer &l) : JSONParserCore(l)
					{
					}

	/**
	 *	Runs the parse through the protected parseFile and reports whether
	 *	the top-level parse completed.
	 */
	bool				runParse()
					{
					return parseFile();
					}

	void				null() override
					{
					events.push_back("null");
					}
	void				boolean(bool value) override
					{
					events.push_back(value ? "boolean:true" : "boolean:false");
					}
	void				integer(int64_t value) override
					{
					events.push_back("integer:" + std::to_string(value));
					}
	void				real(double value) override
					{
					events.push_back("real:" + std::to_string(value));
					}
	void				string(std::string &value) override
					{
					events.push_back("string:" + value);
					}
	void				startArray() override
					{
					events.push_back("startArray");
					}
	void				endArray() override
					{
					events.push_back("endArray");
					}
	void				startObject() override
					{
					events.push_back("startObject");
					}
	void				endObject() override
					{
					events.push_back("endObject");
					}
	void				objectKey(std::string &value) override
					{
					events.push_back("objectKey:" + value);
					}

	std::vector<std::string> events;
};

/**
 *	Names every JSONErrorType value so tests can assert on readable codes.
 */
const char				*errorTypeName(JSONErrorType type)
					{
					switch (type) {
						case JSONErrorType::None:					return "None";
						case JSONErrorType::CloseObjAfterComma:		return "CloseObjAfterComma";
						case JSONErrorType::CloseArrayNotObj:		return "CloseArrayNotObj";
						case JSONErrorType::ObjKeyNotString:		return "ObjKeyNotString";
						case JSONErrorType::ObjMissingColon:		return "ObjMissingColon";
						case JSONErrorType::ObjMissingComma:		return "ObjMissingComma";
						case JSONErrorType::CloseArrayAfterComma:	return "CloseArrayAfterComma";
						case JSONErrorType::CloseObjNotArray:		return "CloseObjNotArray";
						case JSONErrorType::ArrayMissingComma:		return "ArrayMissingComma";
						case JSONErrorType::UnexpectedEOF:			return "UnexpectedEOF";
						case JSONErrorType::UnexpectedToken:		return "UnexpectedToken";
						case JSONErrorType::UnbalancedCloseTokens:	return "UnbalancedCloseTokens";
						case JSONErrorType::InternalWrapped:		return "InternalWrapped";
						case JSONErrorType::InternalUnwrapped:		return "InternalUnwrapped";
					}
					return "?";
					}

} // anonymous namespace

std::string			parseEventLog(const std::string &json)
{
	StringInputStream is(json);
	JSONLexer lexer(is);
	EventRecorderParser parser(lexer);

	bool ok = parser.runParse();

	std::string log;
	for (const auto &event: parser.events) {
		log += event;
		log += "\n";
	}
	log += ok ? "parseResult:ok\n" : "parseResult:failed\n";
	return log;
}

std::string			parseErrorLog(const std::string &json)
{
	StringInputStream is(json);
	JSONLexer lexer(is);
	JSONParser parser(lexer);

	(void) parser.parse();

	std::string report;
	for (const auto &err: parser.errors) {
		report += errorTypeName(err.getError());
		report += ":";
		report += std::to_string(err.getLine());
		const std::string &ctx = err.getContext();
		if (!ctx.empty()) {
			report += ":";
			report += ctx;
		}
		report += "\n";
	}
	return report;
}

bool				parseFails(const std::string &json)
{
	StringInputStream is(json);
	return JSONTokenizer(is) == nullptr;
}

std::string			lexTokenTrace(const std::string &json)
{
	StringInputStream is(json);
	JSONLexer lexer(is);

	std::string trace;
	for (;;) {
		int16_t token = lexer.readToken();
		if (token == -1) {
			trace += "eof\n";
			break;
		} else if (token == (int16_t) JSONLexerToken::String) {
			trace += "String:" + lexer.token + "\n";
		} else if (token == (int16_t) JSONLexerToken::Token) {
			trace += "Token:" + lexer.token + "\n";
		} else if (token == (int16_t) JSONLexerToken::Number) {
			trace += "Number:" + lexer.token + "\n";
		} else {
			trace += "char:";
			trace += (char) token;
			trace += "\n";
		}
	}
	return trace;
}

/****************************************************************************/
/*	Generation: JSONBuilder scenarios                                       */
/****************************************************************************/

std::string			captureBuilderError(BuilderViolation violation)
{
	try {
		switch (violation) {
			case BuilderViolation::keyOutsideObject: {
				JSONBuilder b;
				b.array();
				b.key("k");
				break;
			}
			case BuilderViolation::missingKeyInObject: {
				JSONBuilder b;
				b.object();
				b.value((int64_t) 1);
				break;
			}
			case BuilderViolation::multipleKeys: {
				JSONBuilder b;
				b.object();
				b.key("a");
				b.key("b");
				break;
			}
			case BuilderViolation::missingValueAfterKey: {
				JSONBuilder b;
				b.object();
				b.key("a");
				b.end();
				break;
			}
			case BuilderViolation::endWithEmptyStack: {
				JSONBuilder b;
				b.end();
				break;
			}
			case BuilderViolation::unbalancedInsert: {
				JSONBuilder b;
				b.value((int64_t) 1);
				b.value((int64_t) 2);
				break;
			}
			case BuilderViolation::unclosedContainer: {
				JSONBuilder b;
				b.object();
				(void) b.build();
				break;
			}
		}
	} catch (const std::runtime_error &e) {
		return e.what();
	}
	return "no error";
}

std::shared_ptr<const JSONNode>
					buildFlatObject()
{
	JSONBuilder builder;
	builder.object()
		.put("name", std::string("woody"))
		.put("age", (int64_t) 42)
		.put("score", 9.5)
		.put("active", true)
		.putNull("pet")
		.key("nick")
		.value(std::string("wb"))
		.end();
	return builder.build();
}

std::shared_ptr<const JSONNode>
					buildNestedStructure()
{
	JSONBuilder builder;
	builder.object()
		.key("list")
		.array()
			.value((int64_t) 1)
			.value(std::string("two"))
			.value(false)
			.nullValue()
			.object()
				.put("deep", (int64_t) -7)
				.put("ratio", 0.25)
				.end()
			.end()
		.key("meta")
		.object()
			.put("version", (int64_t) 2)
			.put("beta", false)
			.end()
		.end();
	return builder.build();
}

std::string			builderStringLiteralPutJSON()
{
	JSONBuilder builder;
	builder.object()
		.put("k", "v")
		.end();
	return JSONToString(builder.build(), 0);
}

std::string			builderToStringDefault()
{
	JSONBuilder builder;
	builder.object()
		.put("a", (int64_t) 1)
		.end();
	return builder.toString();
}

std::string			describeNumber(const JSONNumber &number)
{
	switch (number.getType()) {
		case JSONNumber::JSONNumberInteger:
			return "integer";
		case JSONNumber::JSONNumberReal:
			return "real";
		case JSONNumber::JSONNumberBoolean:
			return "boolean";
	}
	return "?";
}

/****************************************************************************/
/*	Streams and error records                                                */
/****************************************************************************/

std::string			readLineReport(const std::string &input)
{
	StringInputStream is(input);

	std::string report;
	for (;;) {
		auto line = is.readLine();
		if (line) {
			report += *line;
			report += "\n";
		} else {
			Error err = line.error().error;
			if (err == Error::eof) {
				report += "EOF\n";
			} else {
				report += "ERROR:" + std::to_string((int) err) + "\n";
			}
			break;
		}
	}
	return report;
}

std::string			bufferedChunkReport(const std::string &data, size_t chunkSize)
{
	StringInputStream is(data);
	BufferedInputStream buffered(is);

	std::vector<uint8_t> buffer(chunkSize);
	std::string report;

	for (;;) {
		auto result = buffered.read(buffer.data(), chunkSize);
		if (!result) {
			if (result.error().error != Error::eof) {
				report += "ERROR\n";
			}
			break;
		}
		if (!report.empty()) {
			report += ",";
		}
		report += std::to_string(*result);
	}

	report += buffered.eof() ? "|eof=1" : "|eof=0";
	return report;
}

std::string			bufferedPushBackReport()
{
	StringInputStream is("ignored");
	BufferedInputStream buffered(is);

	// Push three bytes and read them back; push-back unwinds LIFO.
	buffered.push((uint8_t) 'A');
	buffered.push((uint8_t) 'B');
	buffered.push((uint8_t) 'C');

	std::string readBack;
	for (int i = 0; i < 3; ++i) {
		auto byte = buffered.readByte();
		if (byte) {
			readBack += (char) *byte;
		}
	}

	// Fill the push-back stack, then attempt one push too many.
	size_t accepted = 0;
	for (int i = 0; i < 8; ++i) {
		if (buffered.push((uint8_t) ('a' + i))) {
			++accepted;
		}
	}
	auto overflow = buffered.push((uint8_t) 'z');

	// Reset discards both the pushed-back bytes and any buffered data; the
	// next read goes back to the underlying stream.
	buffered.reset();
	auto afterReset = buffered.readByte();

	// Push three bytes back up again and drain them through read() rather
	// than readByte(); the push stack must unwind LIFO there as well.
	buffered.push((uint8_t) 'A');
	buffered.push((uint8_t) 'B');
	buffered.push((uint8_t) 'C');
	uint8_t chunk[3];
	auto drained = buffered.read(chunk, sizeof(chunk));
	std::string drainedText;
	if (drained && *drained == sizeof(chunk)) {
		drainedText.assign((const char *) chunk, *drained);
	} else {
		drainedText = "?";
	}

	std::string report = "readBack=" + readBack;
	report += "|accepted=" + std::to_string(accepted);
	if (overflow) {
		report += "|overflow=none";
	} else {
		report += "|overflow=" + overflow.error().toString();
	}
	report += "|afterReset=";
	report += afterReset ? (char) *afterReset : '?';
	report += "|drained=" + drainedText;
	report += buffered.eof() ? "|eof=1" : "|eof=0";
	return report;
}

std::string			readFileReport(const std::string &path)
{
	FILE *f = fopen(path.c_str(), "rb");
	if (f == nullptr) {
		return "ERROR:no-file";
	}

	// FileInputStream owns and closes the FILE; BufferedInputStream borrows
	// the FileInputStream, so declare it second and it dies first.
	FileInputStream file(f);
	BufferedInputStream buffered(file);

	std::string result;
	for (;;) {
		auto byte = buffered.readByte();
		if (!byte) {
			break;
		}
		result += (char) *byte;
	}
	result += buffered.eof() ? "|eof=1" : "|eof=0";
	return result;
}

std::string			posixErrorDescription(int posixCode)
{
	ErrorRecord record(Error::eof, codeagent::error::OSErrorType::posix, posixCode);
	return record.toString();
}

std::string			sslErrorDescription(int sslCode)
{
	ErrorRecord record(Error::sslNewFailure, codeagent::error::OSErrorType::ssl, sslCode);
	return record.toString();
}

std::string			allErrorDescriptions()
{
	std::string report;
	for (int code = 0; code <= 31; ++code) {
		ErrorRecord record(static_cast<Error>(code));
		std::string text = record.toString();
		if (!text.empty()) {
			report += text;
			report += "\n";
		}
	}
	return report;
}

} // namespace codeagent::json::test
