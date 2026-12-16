/**
 * @file JSONParser.h
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONParser.h brief summary
 *
 * Fuller description of what this does
 */

#ifndef JSONPARSER_H
#define JSONPARSER_H

#include "JSONData.h"
#include "JSONParserCore.h"

namespace resilientjson::json {

/**
 *	@class JSONParser
 *	@brief Parses a JSON file into a DOM-like hierarchy
 *
 *	This is a concrete implementation of the JSONParser class which builds
 *	a DOM object model and returns it when done. The DOM object model is
 *	constructed as best as possible if there are any errors.
 */

class JSONParser: public JSONParserCore
{
	public:
						JSONParser(JSONLexer &l) : JSONParserCore(l)
							{
							}
		virtual			~JSONParser() = default;

		/**
		 * Parse the file. Errors are stored in the error array
		 *
		 * @return The root node of our parsed JSON file, or null if
		 * the errors were too catastrophic.
		 */
		std::shared_ptr<const JSONNode>	parse();

		/*
		 *	Interface
		 */

		void			null() override;
		void			boolean(bool value) override;
		void			integer(int64_t value) override;
		void			real(double value) override;
		void			string(std::string &value) override;

		void			startArray() override;
		void			endArray() override;

		void			startObject() override;
		void			endObject() override;
		void			objectKey(std::string &value) override;

	private:
		void			addValue(const std::shared_ptr<JSONNode> &node);

		std::shared_ptr<JSONNode> root;
		std::string		key;
		std::vector<std::shared_ptr<JSONNode>> stack;
};

}

#endif //JSONPARSER_H
