//
//  JSONRecordParser.cpp
//  DecompileOnboarding
//
//  Created by William Woody on 9/10/21.
//

#include "JSONData.h"
#include "JSONParser.h"


namespace resilientjson::json {

/****************************************************************************/
/*																			*/
/*	JSON Parser																*/
/*																			*/
/****************************************************************************/

/*	JSONParser::parse
 *
 *		Parse the next item
 */

std::shared_ptr<const JSONNode>	JSONParser::parse()
{
	/*
	 *	Wipe out the old stack.
	 */

	stack.clear();
	root = NULL;
	
	/*
	 *	Start up the parser
	 */
	
	bool success = parseFile();
	if (!success) return NULL;				// On error, give up.
	
	/*
	 *	We should have one object on the stack. If we don't, something went
	 *	haywire (like an unbalanced stack).
	 */
	
	if (stack.size() != 0) {
		error(JSONErrorType::UnbalancedCloseTokens);
		return NULL;
	}
	
	return root;
}

/****************************************************************************/
/*																			*/
/*	JSON Parser																*/
/*																			*/
/****************************************************************************/

void JSONParser::addValue(const std::shared_ptr<JSONNode> &node)
{
	std::shared_ptr<JSONObject> obj;
	std::shared_ptr<JSONArray> arr;

	if (root == NULL) {
		root = node;
	} else if (stack.size() < 1) {
		error(JSONErrorType::InternalWrapped);
	} else {
		auto tmp = stack.back();
		if (nullptr != (obj = std::dynamic_pointer_cast<JSONObject>(tmp))) {
			obj->map[key] = node;
		} else if (nullptr != (arr = std::dynamic_pointer_cast<JSONArray>(tmp))) {
			arr->array.push_back(node);
		} else {
			error(JSONErrorType::InternalUnwrapped);
		}
	}
}

void JSONParser::null()
{
	addValue(std::make_shared <JSONNull>());
}

void JSONParser::boolean(bool value)
{
	addValue(std::make_shared <JSONNumber>(value));
}

void JSONParser::integer(int64_t value)
{
	addValue(std::make_shared <JSONNumber>(value));
}

void JSONParser::real(double val)
{
	addValue(std::make_shared <JSONNumber>(val));
}

void JSONParser::string(std::string &value)
{
	addValue(std::make_shared <JSONString>(value));
}

void JSONParser::startArray()
{
	const auto newArray = std::shared_ptr<JSONArray>(new JSONArray);
	
	addValue(newArray);				// Add empty array to the container
	stack.push_back(newArray);
}

void JSONParser::endArray()
{
	stack.pop_back();
}

void JSONParser::startObject()
{
	const auto newObject = std::shared_ptr<JSONObject>(new JSONObject);
	
	addValue(newObject);
	stack.push_back(newObject);
}

void JSONParser::endObject()
{
	stack.pop_back();
}

void JSONParser::objectKey(std::string &value)
{
	key = value;
}

}
