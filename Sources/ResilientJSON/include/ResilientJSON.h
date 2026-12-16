/**
 * @file ResilientJSON.h
 * @author William Woody
 * @date 6/28/25
 * @copyright 2020, 2025 William Woody All rights reserved.
 * @brief JSON.h provides a robust error correcting JSON parser.
 *
 * JSON provides a robust, error correcting JSON parser for parsing JSON,
 * including JSON that may be malformed, or which may have various syntax
 * problems. When this encounters errors this makes a best guess attempt at
 * parsing what is there, correcting for mistakes along the way. There are
 * no guarantees if the JSON is ill-formed that the ultimate representation
 * will represent the intent of the ill-formed JSON code. But it should get
 * relatively close.
 *
 * This parses the JSON provided into a collection of DOM objects which can
 * then be used to obtain the contents of the parsed results.
 */

#ifndef ResilientJSON_h
#define ResilientJSON_h

#include "JSONData.h"
#include "JSONErrors.h"
#include "JSONParser.h"
#include "JSONStringify.h"
#include "JSONValue.h"
#include "JSONTokenizer.h"
#include "JSONBuilder.h"

#endif /* ResilientJSON_h */
