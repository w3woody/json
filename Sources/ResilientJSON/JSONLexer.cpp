//
//  JSONLexer.cpp
//  JSONSyntaxChecker
//
//  Created by William Woody on 11/16/20.
//

#include "JSONLexer.h"

namespace resilientjson::json {

/****************************************************************************/
/*																			*/
/*	JSON Lexer																*/
/*																			*/
/****************************************************************************/

/*	JSONLexer::JSONLexer
 *
 *		Lexer engine
 */

JSONLexer::JSONLexer(PushBackInputStream &f) : file(f)
{
	line = 1;
	pushBack = false;
}

JSONLexer::~JSONLexer()
{
}

/****************************************************************************/
/*																			*/
/*	JSON Lexer																*/
/*																			*/
/****************************************************************************/

/*	JSONLexer::readChar
 *
 *		Read the next character in the stream. Note this reads as 8-bit bytes,
 *	and does not validate unicode as UTF-8 characters.
 */

int JSONLexer::readChar()
{
	auto ret = file.readByte();
	if (!ret) return -1;		// On any error treat as EOF
	if (*ret == '\n') ++line;	// Newline counter on '\n'
	return *ret;
}

/*	JSONLexer::pushChar
 *
 *		Push the read character back for re-reading again
 */

void JSONLexer::pushChar(int ch)
{
	if (ch == '\n') --line;
	if (ch != -1) {
		file.push((uint8_t)ch);
	}
}

/*	toHexValue
 *
 *		Convert character to hex
 */

static int toHexValue(char ch)
{
	if ((ch >= '0') && (ch <= '9')) return ch - '0';
	if ((ch >= 'a') && (ch <= 'f')) return 10 + ch - 'a';
	if ((ch >= 'A') && (ch <= 'F')) return 10 + ch - 'A';
	return 0;
}

/*	JSONLexer::readToken
 *
 *		Read the next token in the stream
 */

int16_t JSONLexer::readToken()
{
	int c;
	
	/*
	 *	If we need to, return last token
	 */
	
	if (pushBack) {
		pushBack = false;
		return lastToken;
	}
	
	/*
	 *	Skip whitespace
	 */
	
	while (isspace(c = readChar())) ;
	if (c == -1) {
		lastToken = -1;		/* At EOF; clear lastToken so that a subsequent
							 * pushToken() re-delivers EOF rather than a stale
							 * token (which can recurse forever in the parser) */
		return -1;
	}
	
	/*
	 *	Parse strings
	 */

	lastLine = line;

	token.clear();
	if (c == '"') {
		while (((c = readChar()) != '"') && (c != -1)) {
			if (c == '\\') {
				/*
				 *	Escape processing.
				 */
				
				c = readChar();
				if (c == 'u') {
					/*
					 *	Hex escape. Note hex escape runs 0x0000 to 0xFFFF
					 */
					 
					uint16_t hex = 0;
					int ct = 0;
					while (ct++ < 4) {
						c = readChar();
						if (isxdigit(c)) {
							hex = (hex << 4) | toHexValue(c);
						} else {
							pushChar(c);
							break;
						}
					}
					
					/*
					 *	Convert the hex value to UTF-8.
					 */
					
					if (hex < 0x80) {
						token.push_back((char)hex);
					} else if (hex < 0x800) {
						token.push_back((char)(0xC0 | (hex >> 6)));
						token.push_back((char)(0x80 | (0x3F & hex)));
					} else {
						token.push_back((char)(0xE0 | (hex >> 12)));
						token.push_back((char)(0x80 | (0x3F & (hex >> 6))));
						token.push_back((char)(0x80 | (0x3F & hex)));
					}
				} else if (c == 'b') {
					token.push_back('\b');
				} else if (c == 'f') {
					token.push_back('\f');
				} else if (c == 'n') {
					token.push_back('\n');
				} else if (c == 'r') {
					token.push_back('\r');
				} else if (c == 't') {
					token.push_back('\t');
				} else {
					token.push_back((char)c);
				}
			} else {
				token.push_back((char)c);
			}
		}
		
		return lastToken = static_cast<int>(JSONLexerToken::String);
	}
	
	if (isalpha(c)) {
		/*
		 *	Parse token.
		 */
		
		while (isalnum(c) || (c == '_')) {
			token.push_back((char)c);
			c = readChar();
		}
		pushChar(c);
		
		return lastToken = static_cast<int>(JSONLexerToken::Token);
	}
	
	if (isdigit(c) || (c == '-')) {
		token.push_back((char)c);
		
		/*
		 *	Parse numeric value. (If we start with a minus sign, make sure the
		 *	next token is a digit. If not, then it's a minus sign.)
		 */
		
		if (c == '-') {
			c = readChar();
			if (!isdigit(c)) {
				pushChar(c);
				
				return lastToken = '-';
			} else {
				token.push_back((char)c);
			}
		}
		
		/*
		 *	At this point we've seen a single digit. Continue gathering digits
		 *	until we hit a decimal or something else.
		 */
		
		for (;;) {
			c = readChar();
			if (isdigit(c)) {
				token.push_back((char)c);
			} else {
				break;
			}
		}
		
		if (c == '.') {
			token.push_back((char)c);
			
			for (;;) {
				c = readChar();
				if (isdigit(c)) {
					token.push_back((char)c);
				} else {
					break;
				}
			}
		}
		
		if ((c == 'e') || (c == 'E')) {
			token.push_back((char)c);
			
			c = readChar();
			if ((c == '-') || (c == '+')) {
				token.push_back((char)c);
			} else {
				pushChar(c);
			}
			
			for (;;) {
				c = readChar();
				if (isdigit(c)) {
					token.push_back((char)c);
				} else {
					break;
				}
			}
		}
		
		pushChar(c);
		return lastToken = static_cast<int>(JSONLexerToken::Number);
	}
	
	/*
	 *	Return single character
	 */
	
	token.push_back((char)c);
	return lastToken = c;
}

}
