/**
 * @file JSONBuilder.cpp
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONBuilder.cpp brief summary
 *
 * Fuller description of what this does
 */

#include "JSONBuilder.h"

#include <stack>

#include "JSONStringify.h"

namespace resilientjson::json {

/****************************************************************************/
/*																			*/
/*	Convenience Builder														*/
/*																			*/
/****************************************************************************/

void JSONBuilder::add(std::shared_ptr <JSONNode> node)
{
	if (root == nullptr) {
		root = node;
	} else {
		if (stack.empty()) {
			throw std::runtime_error("Unbalanced Insert");
		}

		const std::shared_ptr<JSONNode> &top = stack.top();
		if (auto array = std::dynamic_pointer_cast<JSONArray>(top)) {
			array->array.push_back(node);
		} else if (auto obj = std::dynamic_pointer_cast<JSONObject>(top)) {
			if (!inFieldName) {
				throw std::runtime_error("Missing key");
			}
			obj->map[keyName] = node;
			inFieldName = false;
		} else {
			throw std::runtime_error("Illegal Nesting");
		}
	}
}


JSONBuilder &JSONBuilder::object()
{
	std::shared_ptr<JSONObject> object = std::make_shared<JSONObject>();
	add(object);
	stack.push(object);

	return *this;
}

JSONBuilder &JSONBuilder::array()
{
	std::shared_ptr<JSONArray> array = std::make_shared<JSONArray>();
	add(array);
	stack.push(array);

	return *this;
}

JSONBuilder &JSONBuilder::end()
{
	if (inFieldName) {
		throw std::runtime_error("Key must be followed by value");
	}
	if (stack.empty()) {
		throw std::runtime_error("Unbalanced end");
	}
	stack.pop();

	return *this;
}

JSONBuilder &JSONBuilder::key(const std::string &key)
{
	// Make sure we have an object on our stack
	if (stack.empty()) {
		throw std::runtime_error("Key must be in object");
	}
	if (nullptr == std::dynamic_pointer_cast<JSONObject>(stack.top())) {
		throw std::runtime_error("Key must be in object");
	}
	if (inFieldName) {
		throw std::runtime_error("Multiple key declarations");
	}

	inFieldName = true;
	keyName = key;
	return *this;
}

JSONBuilder &JSONBuilder::value(const std::string &value)
{
	std::shared_ptr<JSONString> s = std::make_shared<JSONString>(value);
	add(s);
	return *this;
}

JSONBuilder &JSONBuilder::value(const char *value)
{
	std::shared_ptr<JSONString> s = std::make_shared<JSONString>(std::string(value));
	add(s);
	return *this;
}

JSONBuilder &JSONBuilder::value(int64_t value)
{
	std::shared_ptr<JSONNumber> n = std::make_shared<JSONNumber>(value);
	add(n);
	return *this;
}

JSONBuilder &JSONBuilder::value(double value)
{
	std::shared_ptr<JSONNumber> n = std::make_shared<JSONNumber>(value);
	add(n);
	return *this;
}

JSONBuilder &JSONBuilder::value(bool value)
{
	std::shared_ptr<JSONNumber> n = std::make_shared<JSONNumber>(value);
	add(n);
	return *this;
}

JSONBuilder &JSONBuilder::nullValue()
{
	std::shared_ptr<JSONNull> n = std::make_shared<JSONNull>();
	add(n);
	return *this;
}

std::shared_ptr<const JSONNode> JSONBuilder::build() const
{
	if (!stack.empty()) {
		throw std::runtime_error("Unclosed object or array");
	}
	return root;
}

std::string JSONBuilder::toString() const
{
	return JSONToString(build());
}

}
