/**
 * @file JSONStringify.h
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONStringify.h brief summary
 *
 * Fuller description of what this does
 */

#ifndef JSONSTRINGIFY_H
#define JSONSTRINGIFY_H

#include "JSONData.h"

namespace resilientjson::json {

/**
 * Formats a block of JSON
 * @param root The top of the JSON hierarchy to write
 * @param indent The number of spaces to indent. If zero, this does not
 * attempt to pretty print format the JSON, but instead returns the data
 * on a single line.
 * @return The formatted JSON text
 */
extern std::string JSONToString(std::shared_ptr<const JSONNode> root, int indent = 4);

}

#endif //JSONSTRINGIFY_H
