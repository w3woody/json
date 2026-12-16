/**
 * @file JSONParserCore.h
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONParserCore.h brief summary
 *
 * Fuller description of what this does
 */

#ifndef JSONPARSERCORE_H
#define JSONPARSERCORE_H

#include "JSONLexer.h"
#include "JSONErrors.h"

namespace resilientjson::json {

/**
 *	@class JSONParserCore
 *	@brief Implements a SAX-style interface for parsing JSON files
 *
 *	The JSON parser and syntax checker. Note that this implements a SAX-like
 *	parsing strategy with various callbacks to construct the objects as the
 *	tokens are discovered during the parsing process.
 *
 *	This is a virtual class which expects to be overridden by a class that
 *	implements the interface methods outlined below.
 */

class JSONParserCore
{
	public:
						JSONParserCore(JSONLexer &l) : lexer(l)
						{
						}
		virtual			~JSONParserCore() = default;

		/**
		 * @name SAX-like Parsing Callbacks
		 * @brief Event callbacks triggered during JSON parsing
		 *
		 * These methods are called by the parser as it encounters different elements
		 * in the JSON document, similar to how SAX parsers work for XML. Override
		 * these methods in a derived class to handle JSON parsing events.
		 */

		///@{

		/**
		 * @brief Called when a JSON null value is encountered
		 */
		virtual void    null() = 0;

		/**
		 * @brief Called when a JSON boolean value is encountered
		 * @param value The boolean value (true or false)
		 */
		virtual void    boolean(bool value) = 0;

		/**
		 * @brief Called when a JSON integer value is encountered
		 * @param value The integer value
		 */
		virtual void    integer(int64_t value) = 0;

		/**
		 * @brief Called when a JSON floating-point value is encountered
		 * @param value The floating-point value
		 */
		virtual void    real(double value) = 0;

		/**
		 * @brief Called when a JSON string value is encountered
		 * @param value The string value
		 */
		virtual void    string(std::string &value) = 0;

		/**
		 * @brief Called at the beginning of a JSON array
		 */
		virtual void    startArray() = 0;

		/**
		 * @brief Called at the end of a JSON array
		 */
		virtual void    endArray() = 0;

		/**
		 * @brief Called at the beginning of a JSON object
		 */
		virtual void    startObject() = 0;

		/**
		 * @brief Called at the end of a JSON object
		 */
		virtual void    endObject() = 0;

		/**
		 * @brief Called when a key in a JSON object is encountered
		 * @param value The key string
		 */
		virtual void    objectKey(std::string &value) = 0;
		///@}

		/**
		 *	The list of errors that were uncovered during parsing.
		 */

		std::vector<JSONError> errors;

	protected:
		/**
		 * Records the error into the list of errors. This is a
		 * convenience routine.
		 *
		 * @param errCode Error code
		 * @param opt Optional parameters
		 */
		void			error(JSONErrorType errCode, std::string opt = "");

		/**
		 * Parse the JSON file.
		 *
		 * @return true if this was successful, false if not
		 */
		bool			parseFile();


	private:
		bool			parseObject();
		bool			parseArray();
		bool			parseValue();

		JSONLexer		&lexer;
};

}

#endif //JSONPARSERCORE_H
