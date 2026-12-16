/**
 * @file BufferedInputStream.cpp
 * @author William Woody
 * @date 7/5/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief BufferedInputStream.cpp brief summary
 *
 * Fuller description of what this does
 */

#include "Streams.h"

namespace resilientjson::streams {

/**
 * Reads from our stream using the underlying read buffer.
 * Note that this does not block in an attempt to get the
 * full size of the requested data; instead, this will block
 * only as necessary to perform a single read--but will otherwise
 * return only what data is available. This implies the read size
 * may be smaller than the requested size, especially if reading
 * from a network or streamed connection.
 *
 * @param buffer The buffer to read to
 * @param length The maximum number of bytes to read
 * @return The number of bytes read (at least 1) or an error.
 */

Result<size_t> BufferedInputStream::read(void *buffer, size_t length)
{
	uint8_t *ptr = (uint8_t *)buffer;

	/**
	 *	First, pull bytes off the push stack.
	 */

	size_t bytesRead = 0;
	while ((pushPos > 0) && (bytesRead < length)) {
		ptr[bytesRead++] = pushStack[--pushPos];
	}
	if (bytesRead >= length) return bytesRead;

	/*
	 *	Now read what's in our round robin buffer, if any data
	 *	is available
	 */

	size_t remaining = length - bytesRead;
	if (bufStart < bufEnd) {
		size_t rsize = bufEnd - bufStart;
		if (rsize > remaining) rsize = remaining;

		memmove(ptr + bytesRead, buf.get() + bufStart, rsize);
		bytesRead += rsize;
		bufStart += rsize;
		remaining -= rsize;
	}

	if (bytesRead >= length) return bytesRead;

	/*
	 *	Now read the next collection of bytes from our input stream, or
	 *	read them directly from the input stream, depending on the size
	 *	of this request. Essentially pick which is bigger.
	 */

	bufStart = 0;
	bufEnd = 0;

	if (remaining > bufferSize) {
		/*
		 *	The amount of data we want is bigger than our internal
		 *	buffer, so don't bother buffering the data. Just get the
		 *	read from the underlying stream and return what we get.
		 */

		auto val = input.read(ptr + bytesRead, remaining);
		if (!val) {
			if (val.error().error != Error::eof) {
				if (bytesRead != 0) return bytesRead;
				return Error::eof;
			} else {
				if (bytesRead != 0) {
					return bytesRead;		// Don't discard a partial read
				}							// just because we hit EOF
				return val.error();
			}
		} else {
			return bytesRead + *val;
		}
	} else {
		/*
		 *	The amount of data we want is smaller than our buffer. So
		 *	we fill our buffer and partition the data out from there.
		 */

		auto val = input.read(buf.get(), bufferSize);
		if (!val) {
			if (bytesRead != 0) {
				return bytesRead;			// Don't discard a partial read
			}								// just because we hit EOF
			return val.error();
		}

		bufEnd = *val;

		/*
		 *	Now pull the data from the buffer we just read. What we just
		 *	read could be smaller than what we want; in that case we
		 *	return immediately the smaller size.
		 */

		size_t rsize = bufEnd;			// bufSize is known to be 0
		if (rsize > remaining) rsize = remaining;
		memmove(ptr + bytesRead, buf.get(), rsize);
		bufStart = rsize;
		return bytesRead + rsize;
	}
}

/**
 * Reads a byte from the input stream. If we have buffere data we read
 * directly from that.
 *
 * @return The next byte or error code
 */
Result <uint8_t> BufferedInputStream::readByte()
{
	// This is **way** faster than passing to our read, if we have
	// data in the buffer store.
	if (pushPos > 0) {
		// First, check the push stack to see if we pushed anything
		return pushStack[--pushPos];
	}
	if (bufStart < bufEnd) {
		// Next, check if there's data in our buffer we can return
		return buf[bufStart++];
	}

	// This is more predictable than trying to do it ourselves.
	uint8_t tmp;
	auto result = read(&tmp,1);
	if (!result) return result.error();
	return tmp;
}

/**
 *	Returns true if we're at the EOF and we have no data left in our
 *	buffer
 */

bool BufferedInputStream::eof() const
{
	return (bufStart >= bufEnd) && input.eof();
}

}
