/**
 * @file JSONBuilder.h
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONBuilder.h brief summary
 *
 * Fuller description of what this does
 */

#ifndef JSONBUILDER_H
#define JSONBUILDER_H

#include <stack>
#include <string>

#include "JSONData.h"

namespace codeagent::json {
/**
 * @class JSONBuilder
 * @brief A class for building JSON data structures programmatically.
 *
 * JSONBuilder provides fluent-style methods to construct JSON objects and arrays.
 * It supports adding key-value pairs, nested objects and arrays, and building a
 * complete JSON data structure that can be converted to a string representation.
 */
class JSONBuilder {
	public:
								JSONBuilder()
								{
									inFieldName = false;
								}
								~JSONBuilder() = default;

		JSONBuilder				&object();
		JSONBuilder				&end();
		JSONBuilder				&array();

		JSONBuilder				&key(const std::string &key);

		JSONBuilder				&value(const std::string &value);
		JSONBuilder				&value(const char *value);
		JSONBuilder				&value(int64_t value);
		JSONBuilder				&value(double value);
		JSONBuilder				&value(bool value);
		JSONBuilder				&nullValue();

		JSONBuilder				&put(const std::string &k, const std::string &v)
		{
			return key(k).value(v);
		}
		JSONBuilder				&put(const std::string &k, const char *v)
		{
			return key(k).value(std::string(v));
		}
		JSONBuilder				&put(const std::string &k, int64_t v)
		{
			return key(k).value(v);
		}
		JSONBuilder				&put(const std::string &k, double v)
		{
			return key(k).value(v);
		}
		JSONBuilder				&put(const std::string &k, bool v)
		{
			return key(k).value(v);
		}
		JSONBuilder				&putNull(const std::string &k)
		{
			return key(k).nullValue();
		}

		std::shared_ptr<const JSONNode> build() const;
		std::string				toString() const;

	private:
		bool					inFieldName;
		std::string				keyName;

		std::shared_ptr<JSONNode> root;
		std::stack<std::shared_ptr<JSONNode>> stack;

		void					add(std::shared_ptr<JSONNode> node);
};

}

#endif //JSONBUILDER_H
