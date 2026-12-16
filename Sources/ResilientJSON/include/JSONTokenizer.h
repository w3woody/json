/**
 * @file JSONTokenizer.h
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONTokenizer.h brief summary
 *
 * Fuller description of what this does
 */

#ifndef JSONTOKENIZER_H
#define JSONTOKENIZER_H

#include "Streams.h"
#include "JSONData.h"
#include "JSONErrors.h"

namespace resilientjson::json {

using resilientjson::streams::PushBackInputStream;

/**
 * This tokenizes an input stream into JSON. This is a convenience function
 * wrappering various other classes.
 *
 * @param is The input stream to parse
 * @return The parsing result, or an empty pointer if in error
 */
extern std::shared_ptr<const JSONNode> JSONTokenizer(PushBackInputStream &is);

extern std::shared_ptr<const JSONNode> JSONTokenizer(const std::string &input);

}

#endif //JSONTOKENIZER_H
