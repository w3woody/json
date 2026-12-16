/**
 * @file JSONValue.cpp
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONValue.cpp brief summary
 *
 * Fuller description of what this does
 */

#include "JSONValue.h"
#include "JSONStringify.h"

namespace resilientjson::json {

/****************************************************************************/
/*																			*/
/*	JSON Parser																*/
/*																			*/
/****************************************************************************/

JSONValue JSONValue::get(const std::string &key) const
{
	auto obj = std::dynamic_pointer_cast<const JSONObject>(node);
	if (obj != nullptr) {

		auto found = obj->map.find(key);
		if (found != obj->map.end()) {
			return JSONValue(found->second);
		}
	}
	return JSONValue(nullptr);
}

JSONValue JSONValue::get(size_t length) const
{
	auto obj = std::dynamic_pointer_cast<const JSONArray>(node);
	if (obj != nullptr) {
		if (length < obj->array.size()) {
			return JSONValue(obj->array.at(length));
		}
	}
	return JSONValue(nullptr);
}

size_t JSONValue::size() const
{
	auto obj = std::dynamic_pointer_cast<const JSONArray>(node);
	return (obj != nullptr) ? obj->array.size() : 0;
}

bool JSONValue::asBoolean(bool defValue) const
{
	auto obj = std::dynamic_pointer_cast<const JSONNumber>(node);
	return (obj != nullptr) ? obj->boolValue() : defValue;
}

int64_t JSONValue::asInteger(int64_t defValue) const
{
	auto obj = std::dynamic_pointer_cast<const JSONNumber>(node);
	return (obj != nullptr) ? obj->intValue() : defValue;
}

double JSONValue::asReal(double defValue) const
{
	auto obj = std::dynamic_pointer_cast<const JSONNumber>(node);
	return (obj != nullptr) ? obj->realValue() : defValue;
}

std::string JSONValue::asString(const std::string &defValue) const
{
	if (node == nullptr) {
		return defValue;		// Nothing here, so return default value
	}

	auto str = std::dynamic_pointer_cast<const JSONString>(node);
	if (str) return str->string;

	auto obj = std::dynamic_pointer_cast<const JSONNumber>(node);
	if (obj) return obj->stringValue();

	// We don't have a primitive so return the default value
	return defValue;
}

std::string JSONValue::asJSONString(const std::string &defValue) const
{
	// We distinguish between "I don't have an answer" (nullptr) and
	// I have a JSON Null object. If you wish for "I don't have an
	// answer" to be null, set defValue to 'null'
	if (node == nullptr) return defValue;

	// Everything else we pass to our stringification stuff. Note that
	// while things like integers wind up just being returned as a string
	// representation of themselves, strings are returned as escaped
	// strings. This differs from the 'asString' method above, which would
	// return the content of the string.
	//
	// That is, it's the difference between returning abc and "abc".
	//
	// The latter can be passed to JSONTokenizer successfully to turn into
	// a JSON node with type string. The former is an illegal JSON token.

	return JSONToString(node,0);
}

}

