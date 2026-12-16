/**
 * @file JSONValue.h
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONValue.h brief summary
 *
 * Fuller description of what this does
 */

#ifndef JSONVALUE_H
#define JSONVALUE_H

#include "JSONData.h"

namespace resilientjson::json {

/**
 * @class JSONValue
 * @brief Wraps the JSON DOM hierarchy to allow easy extraction of values
 *
 * This class wraps a JSONNode, and allows for a safe and concise way to
 * traverse the DOM structure for quickly extracting data. This relies on
 * the use of a few primitives: primitives for getting a key in an object,
 * getting an item in an array, and getting the values of primitive types,
 * but also representing null if there is a problem.
 */

class JSONValue
{
	public:
		JSONValue(std::shared_ptr<const JSONNode> value) : node(value)
		{
		}

		// Null/empty detection
		bool			isEmpty() const
		{
			return (node == nullptr);
		}
		bool			isNull() const
		{
			return (nullptr != std::dynamic_pointer_cast<const JSONNull>(node));
		}

		// Safe JSONObject lookup
		JSONValue		get(const std::string &key) const;

		// Safe JSONArray lookup
		JSONValue		get(size_t index) const;
		size_t			size() const;

		// Primitive access. Note if this is a primitive object,
		// these return a coersed value
		bool			asBoolean(bool defValue = false) const;
		int64_t			asInteger(int64_t defValue = 0) const;
		double			asReal(double defValue = 0) const;
		std::string		asString(const std::string &defValue = "") const;
		std::string		asJSONString(const std::string &defValue = "") const;

	private:
		std::shared_ptr<const JSONNode> node;
};

}

#endif //JSONVALUE_H
