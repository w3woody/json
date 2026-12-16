/**
 * @file PushBackInputStream.cpp
 * @author William Woody
 * @date 7/5/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief PushBackInputStream.cpp brief summary
 *
 * Fuller description of what this does
 */

#include "Streams.h"

namespace resilientjson::streams {

/**
 *	Reads the next line. That is, read the stream until we hit an
 *	end of line marker
 */

Result<std::string> PushBackInputStream::readLine()
{
	std::string result;
	result.reserve(256);

	for (;;) {
		auto ch = readByte();
		if (!ch) {
			if (ch.error().error != Error::eof) {
				if (result.size() > 0) return result;
				return Error::eof;
			} else {
				return ch.error();
			}
		}
		uint8_t c = *ch;
		if (c == '\r') {
			// Read '\r\n' or '\r'
			ch = readByte();
			if (!ch) {
				if (ch.error().error == Error::eof) {
					return result;
				} else {
					return ch.error();	// Any other error; fail.
				}
			}
			if (*ch != '\n') {
				push(*ch);					// Not a '\n', so push back
			}

			return result;
		} else if (c == '\n') {
			// Read '\n'
			return result;
		} else {
			result.push_back(c);
		}
	}
}

}
