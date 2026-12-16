/**
 * @file JSONLexer.h
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONLexer.h brief summary
 *
 * Fuller description of what this does
 */

#ifndef JSONLEXER_H
#define JSONLEXER_H

#include "Streams.h"
#include <string>
#include <vector>
#include <map>
#include <stdint.h>

namespace resilientjson::json {

using streams::PushBackInputStream;

/****************************************************************************/
/*																			*/
/*	Internal Constants														*/
/*																			*/
/****************************************************************************/

/**
 *	@brief Extended tokens returned by JSONLexer
 *
 *	The JSONLexer readToken method will return the next byte in the input
 *	stream, unless it's a JSON string, a token, or a number, at which point
 *	it will return one of these constants, and put the value of the parsed
 *	token in the JSONLexer 'token' field.
 */

enum class JSONLexerToken : int16_t
{
	String = 256,			///< String token type
	Token,					///< Keyword token type
	Number					///< Numeric token type
};

/****************************************************************************/
/*																			*/
/*	JSON Parser																*/
/*																			*/
/****************************************************************************/

/**
 *	@class JSONLexer
 *	@brief Tokenizes a JSON file for parsing.
 *
 *	JSON Lexer engine. This is a tokenizer which converts a JSON input
 *	stream into an array of tokens. This assumes the file stream is read
 *	as 8-bit bytes; that is, this makes no assumptions about the coding of
 *	the input stream. That means this should work correctly for UTF-8
 *	encoded material.
 *
 *	NOTE: If this encounters a \\u escape in a string, this assumes UTF
 *	encoding, and will replace that string encoding with the correct UTF-8
 *	encoding. This may be an error if the input stream is not UTF-8.
 */

class JSONLexer
{
	public:
		explicit		JSONLexer(PushBackInputStream &f);
						~JSONLexer();

		/**
		 *	Reads the next token from the input stream. This either
		 *	returns the next byte from the stream or, if the stream is
		 *	a JSON string, a JSON token (like 'true' or 'null'), or a
		 *	valid JSON number, this returns the symbols JSON_STRING,
		 *	JSON_TOKEN or JSON_NUMBER
		 *
		 *	Note that this skips whitespace.
		 *
		 *	@return The next token in the stream, or -1 if we're at
		 *	the end of file.
		 */

		int16_t			readToken();

		/**
		 *	Pushes back a single token. This sets an internal flag which
		 *	indicates the next token should be returned again.
		 */
		void			pushToken()
							{
								pushBack = true;
							}


		/**
		 *	This is the string value of the token that was read. For strings
		 *	this represents the escaped value of the contents of the string,
		 *	rather than the literal value stored in the stream. For example,
		 *	if we receive the encoding "\u0041", this will return 'A'. For
		 *	all else this returns the string representation read.
		 */

		std::string		token;

		/**
 		 *	This returns the line on which the last token was read. Useful for
		 *	identifying errors during parsing.
		 */
		uint32_t		getLine() const
		{
								return lastLine;
							}

	private:
		PushBackInputStream &file;
		uint32_t		line;
		uint32_t		lastLine;

		int				readChar();
		void			pushChar(int ch);

		bool			pushBack;
		int16_t			lastToken;
};

}

#endif //JSONLEXER_H
