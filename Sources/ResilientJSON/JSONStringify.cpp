/**
 * @file JSONStringify.cpp
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONStringify.cpp brief summary
 *
 * Fuller description of what this does
 */

#include "JSONData.h"

namespace resilientjson::json {

/****************************************************************************/
/*																			*/
/*	JSON Formatter															*/
/*																			*/
/****************************************************************************/

static std::string JSONStringify(std::string str)
{
	// Quick test to see if I can just pass this through as the body
	// of a JSON string.
	uint8_t *s = (uint8_t *)str.c_str();
	uint8_t *p;
	for (p = s; *p; p++) {
		if ((*p < 32) || (*p > 126)) break;
		if (*p == '"') break;
		if (*p == '\\') break;
	}
	if (*p == 0) return str;

	// Okay, now we have to do the heavy lifting of converting this
	std::string ret;
	ret.reserve(str.size() * 1.5);	// Guess.

	char tmp[32];

	p = s;
	while (*p) {
		uint8_t c = *p++;
		if (c == '\b') {
			ret += "\\b";
		} else if (c == '\f') {
			ret += "\\f";
		} else if (c == '\n') {
			ret += "\\n";
		} else if (c == '\r') {
			ret += "\\r";
		} else if (c == '\t') {
			ret += "\\t";
		} else if (c == '"') {
			ret += "\\\"";
		} else if (c == '\\') {
			ret += "\\\\";
		} else if ((c < ' ') || (c == 127)) {
			// \uXXXX escape of two byte object
			snprintf(tmp,sizeof(tmp),"\\u%04x",c);
			ret += tmp;
		} else if (c < 127) {
			ret += c;
		} else {
			uint16_t ch = 0;
			// So we're at the start of what appears to be a UTF-8
			// multi-byte sequence. First, load the bytes. Note that
			// our UTF conversion does not attempt to deal with UTF-32
			if (c < 0xE0) {
				ch = (c & 0x1F);
				if (*p & 0x80) {
					ch = (ch << 6) | ((*p++) & 0x3F);
				}
			} else if (c < 0xF0) {
				ch = (c & 0x0F);
				if (*p & 0x80) {
					ch = (ch << 6) | ((*p++) & 0x3F);
				}
				if (*p & 0x80) {
					ch = (ch << 6) | ((*p++) & 0x3F);
				}
			}
			snprintf(tmp,sizeof(tmp),"\\u%04x",ch);
			ret += tmp;
		}
	}

	return ret;
}


static std::string JSONToStringInternal(std::shared_ptr<const JSONNode> root, int indent, int depth)
{
	if (root == nullptr) return "";

	auto obj = std::dynamic_pointer_cast<const JSONObject>(root);
	if (obj != nullptr) {
		bool isFirst = true;
		std::string ret = "{";
		if (indent) {
			ret += "\n";
		}
		for (auto &pair: obj->map) {
			if (isFirst) {
				isFirst = false;
				if (indent) ret += std::string(indent + depth, ' ');
			} else {
				ret += ",";
				if (indent) {
					ret += "\n";
					ret += std::string(indent + depth, ' ');
				}
			}
			ret += '"' + JSONStringify(pair.first) + "\":";
			if (indent) ret += " ";		// Add space after ':' for readability
			ret += JSONToStringInternal(pair.second, indent, depth + indent);
		}
		if (indent) {
			ret += "\n";
			ret += std::string(depth, ' ');
		}
		ret += "}";
		return ret;
	}

	auto arr = std::dynamic_pointer_cast<const JSONArray>(root);
	if (arr != nullptr) {
		bool isFirst = true;
		std::string ret = "[";
		if (arr->array.size() > 0) {
			if (indent) {
				ret += "\n";
			}
			for (auto &item: arr->array) {
				if (isFirst) {
					isFirst = false;
					if (indent) ret += std::string(indent + depth, ' ');
				} else {
					ret += ",";
					if (indent) {
						ret += "\n";
						ret += std::string(indent + depth, ' ');
					}
				}
				ret += JSONToStringInternal(item, indent, depth + indent);
			}

			if (indent) {
				ret += "\n";
				ret += std::string(depth, ' ');
			}
		}
		ret += "]";
		return ret;
	}

	auto str = std::dynamic_pointer_cast<const JSONString>(root);
	if (str != nullptr) {
		std::string ret = "\"";
		ret += JSONStringify(str->string);
		ret += "\"";
		return ret;
	}

	auto n = std::dynamic_pointer_cast<const JSONNull>(root);
	if (n != nullptr) {
		return "null";
	}

	auto num = std::dynamic_pointer_cast<const JSONNumber>(root);
	if (num != nullptr) {
		return num->stringValue();
	}

	return "";
}


std::string JSONToString(std::shared_ptr<const JSONNode> root, int indent)
{
	return JSONToStringInternal(root, indent, 0);
}

}
