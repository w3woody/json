/**
 * @file JSONData.cpp
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONData.cpp brief summary
 *
 * Fuller description of what this does
 */

#include "JSONData.h"

namespace resilientjson::json {

/****************************************************************************/
/*																			*/
/*	JSON Objects															*/
/*																			*/
/****************************************************************************/

/* JSONNumber
 *
 *		Note: we use the same object for booleans, because some of our interfaces
 *	allow 0/1 integers to interchange with boolean true/false. G'figure.
 */

JSONNumber::JSONNumber(int64_t val)
{
	u.ivalue = val;
	type = JSONNumberInteger;
}

JSONNumber::JSONNumber(double val)
{
	u.rvalue = val;
	type = JSONNumberReal;
}

JSONNumber::JSONNumber(bool val)
{
	u.bvalue = val;
	type = JSONNumberBoolean;
}

bool JSONNumber::boolValue() const
{
	switch (type) {
		case JSONNumberInteger:
			return u.ivalue != 0;
		case JSONNumberReal:
			return u.rvalue != 0;
		case JSONNumberBoolean:
		default:
			return u.bvalue;
	}
}

double JSONNumber::realValue() const
{
	switch (type) {
		case JSONNumberInteger:
			return u.ivalue;
		case JSONNumberReal:
			return u.rvalue;
		case JSONNumberBoolean:
		default:
			return u.bvalue ? 1 : 0;
	}
}

int64_t JSONNumber::intValue() const
{
	switch (type) {
		case JSONNumberInteger:
			return u.ivalue;
		case JSONNumberReal:
			return u.rvalue;
		case JSONNumberBoolean:
		default:
			return u.bvalue ? 1 : 0;
	}
}

std::string JSONNumber::stringValue() const
{
	char buffer[64];

	switch (type) {
		case JSONNumberInteger:
			snprintf(buffer,sizeof(buffer),"%lld",u.ivalue);
			return buffer;
		case JSONNumberReal:
			snprintf(buffer,sizeof(buffer),"%lf",u.rvalue);
			return buffer;
		case JSONNumberBoolean:
		default:
			return u.bvalue ? "true" : "false";
	}
}

}
