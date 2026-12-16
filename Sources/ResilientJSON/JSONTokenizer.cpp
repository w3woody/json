/**
 * @file JSONTokenizer.cpp
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONTokenizer.cpp brief summary
 *
 * Fuller description of what this does
 */

#include "JSONTokenizer.h"
#include "JSONLexer.h"
#include "JSONParser.h"

namespace codeagent::json {

using namespace codeagent::streams;

std::shared_ptr<const JSONNode> JSONTokenizer(PushBackInputStream &is)
{
	JSONLexer lexer(is);
	JSONParser parser(lexer);

	return parser.parse();
}

std::shared_ptr<const JSONNode> JSONTokenizer(const std::string &input)
{
	StringInputStream is(input);
	return JSONTokenizer(is);
}

}