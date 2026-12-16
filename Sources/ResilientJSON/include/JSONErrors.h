/**
 * @file JSONErrors.h
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONErrors.h brief summary
 *
 * Fuller description of what this does
 */

#ifndef JSONERRORS_H
#define JSONERRORS_H

#include <string>

namespace resilientjson::json {

/**
 *	@brief Error codes for JSON parser errors
 *
 *	During parsing we assemble an array of errors that are encountered. Each
 *	error is associated with a line number and an optional string indicating
 *	the token which may have triggered the error.
 *
 *	Note that there are two types of values: warnings (from 0 to 127)
 *	which represent problems that we could recover from, and errors (from
 *	128 to 255) which represent problems which forced the parser to
 *	discontinue.
 *
 *	In both cases when we encounter issues, we do our best to parse as much
 *	of the JSON as possible.
 *
 *	Note that these errors are **separate** from the global error list. That's
 *	because not all of these are errors, and when we parse a JSON file we may
 *	emit several warnings--all of which is gathered in an array and can likely
 *	be ignored if so desired.
 *
 *	That is, because we're storing an array, this isn't the typical sort of
 *	'proceed and return a single error on failure' pattern we all know and
 *	love.
 */

enum class JSONErrorType : uint8_t
{
	None = 0,					///< No error.
	CloseObjAfterComma,			///< Object ended with ,}
	CloseArrayNotObj,			///< ] instead of expected }
	ObjKeyNotString,			///< Object key should be a string
	ObjMissingColon,			///< Key should have a ':' following
	ObjMissingComma,			///< Key value pair not separated by ','
	CloseArrayAfterComma,		///< Array ended with ,]
	CloseObjNotArray,			///< } instead of expected ]
	ArrayMissingComma,			///< Array items should be spearted by comma

	UnexpectedEOF = 0x80,		///< Unexpected EOF during parsing
	UnexpectedToken,			///< Unexpected or illegal token
	UnbalancedCloseTokens,		///< Unbalanced close tokens
	InternalWrapped,			///< Internal error: multiple values without wrapped object
	InternalUnwrapped,			///< Internal error: wrapped object is not on stack
};

/**
 *	@class JSONError
 *	@brief Represents an error uncovered during parsing of a JSON file.
 *
 *	This encapsulates the errors that are found during parsing. That is,
 *	this provides a standard format to represent errors as we are parsing the
 *	contents of a JSON file.
 */

class JSONError
{
	public:
		/**
		 * Constructs a JSON error object
		 * @param l The line number on which this error happened
		 * @param err The error code for this error
		 * @param ctx Any additional context (such as the illegal token)
		 */
		JSONError(const uint32_t l, const JSONErrorType err, const std::string &ctx) :
								line(l), error(err), context(ctx)
		{
		}

		/**
		 * The line on which this error happened
		 * @return The line
		 */
		uint32_t		getLine() const
		{
			return line;
		}

		/**
		 * The error code for this error
		 * @return Error code
		 */
		JSONErrorType	getError() const
		{
			return error;
		}

		/**
		 * The additional context, such as the illegal token that was skipped
		 * @return Context
		 */
		std::string		getContext() const
		{
			return context;
		}

	private:
		uint32_t		line;
		JSONErrorType	error;
		std::string		context;
};

}

#endif //JSONERRORS_H
