//
//  JSONParser.cpp
//  JSONSyntaxChecker
//
//  Created by William Woody on 11/16/20.
//

#include "JSONParserCore.h"

namespace resilientjson::json {

/****************************************************************************/
/*																			*/
/*	Error Handling															*/
/*																			*/
/****************************************************************************/

/*	JSONParser::warn
 *
 *		Store error
 */

void JSONParserCore::error(JSONErrorType err, std::string opt)
{
	errors.push_back(JSONError(lexer.getLine(), err, opt));
}

/****************************************************************************/
/*																			*/
/*	Internal Parser															*/
/*																			*/
/****************************************************************************/

/*	JSONParser::parse
 *
 *		Parse the input file encapsulated with the JSONLexer object. If
 *	this returns false, there was a problem parsing the results.
 */
 
bool JSONParserCore::parseFile()
{
	errors.clear();
	
	/*
	 *	Read the next object. This recursively decides how to handle the
	 *	rest
	 */
	
	return parseValue();
}

/*	JSONParser::parseValue
 *
 *		Parse the value. This assumes we are at the start of a value to parse,
 *	and assumes the next token is either a start of object, start of array,
 *	true, false, null, a number or a string
 */

bool JSONParserCore::parseValue()
{
	int token = lexer.readToken();
	
	bool done = false;
	
	while (!done) {
		if (token == -1) {
			error(JSONErrorType::UnexpectedEOF);
			return false;
		} else if (token == '{') {
			parseObject();
		} else if (token == '[') {
			parseArray();
		} else if (token == static_cast<int16_t>(JSONLexerToken::Token)) {
			std::string t = lexer.token;
			
			if (t == "true") {
				boolean(true);
			} else if (t == "false") {
				boolean(false);
			} else if (t == "null") {
				null();
			} else {
				/*
				 *	Unexpected string token in stream. Error and abort
				 */
				 
				error(JSONErrorType::UnexpectedToken,t.c_str());
				return false;
			}
		} else if (token == static_cast<int16_t>(JSONLexerToken::String)) {
			string(lexer.token);
		} else if (token == static_cast<int16_t>(JSONLexerToken::Number)) {
			std::string t = lexer.token;

			/*
			 *	Parse number
			 */
			 
			// If this has a '.' in it, assume float, otherwise integer
			if (t.find('.') == std::string::npos) {
				int64_t val = atoll(t.c_str());
				integer(val);
			} else {
				double val = atof(t.c_str());
				real(val);
			}
		} else {
			/*
			 *	Unexpected token in the stream. Warn and skip
			 */
			std::string t = lexer.token;
			error(JSONErrorType::UnexpectedToken,t.c_str());
			token = lexer.readToken();
			continue;
		}
	
		done = true;
	}
	return true;
}

/*	JSONParser::parseObject
 *
 *		Parse the object. This is called after the '{' token is seen
 */

bool JSONParserCore::parseObject()
{
	bool success = true;
	bool tailComma = false;
	
	startObject();
	
	for (;;) {
		/*
		 *	key: value, ...
		 */
		
		int token = lexer.readToken();
		if (token == '}') {
			if (tailComma) {
				error(JSONErrorType::CloseObjAfterComma);
			}
			break;
		}
		if (token == ']') {
			error(JSONErrorType::CloseArrayNotObj);
			break;
		}
		
		if (token != static_cast<int16_t>(JSONLexerToken::String)) {
			error(JSONErrorType::ObjKeyNotString);
		}
		
		objectKey(lexer.token);
		
		/*
		 *	Check ':'
		 */
		
		token = lexer.readToken();
		if (token != ':') {
			error(JSONErrorType::ObjMissingColon);
			lexer.pushToken();
		}
		
		/*
		 *	Read value
		 */
		
		success &= parseValue();
		
		/*
		 *	Read terminating ','
		 */
		
		token = lexer.readToken();
		if (token == -1) {
			success = false;
			error(JSONErrorType::UnexpectedEOF);
			break;
		}
		if (token == '}') {
			break;
		}
		if (token == ']') {
			error(JSONErrorType::CloseArrayNotObj);
			break;
		}
		if (token != ',') {
			error(JSONErrorType::ObjMissingComma);
			lexer.pushToken();
		}
		tailComma = true;
	}
	
	endObject();
	
	return success;
}

/*	JSONParser::parseArray
 *
 *		Parse the array object
 */

bool JSONParserCore::parseArray()
{
	bool success = true;
	bool tailComma = false;
	
	/*
	 *	This is a loop of 'value', 'value'...
	 */
	
	startArray();
	for (;;) {
		int token = lexer.readToken();
		
		if (token == ']') {
			if (tailComma) {
				error(JSONErrorType::CloseArrayAfterComma);
			}
			break;
		}
		if (token == '}') {
			error(JSONErrorType::CloseObjNotArray);
			break;
		}

		lexer.pushToken();
		success &= parseValue();
		
		token = lexer.readToken();
		if (token == -1) {
			success = false;
			error(JSONErrorType::UnexpectedEOF);
			break;
		}
		if (token == ']') {
			break;
		}
		if (token == '}') {
			error(JSONErrorType::CloseObjNotArray);
			break;
		}
		if (token != ',') {
			error(JSONErrorType::ArrayMissingComma);
			lexer.pushToken();
		}
		tailComma = true;
	}
	
	endArray();
	return success;
}

}
