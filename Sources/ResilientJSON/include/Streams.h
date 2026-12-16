/**
 * @file Streams.h
 * @author William Woody
 * @date 6/29/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief Streams.h provides simplified interface declarations and wrapper
 *	objects for reading and writing to an abstract thing
 *
 * Provides a basic input and basic output stream type
 */

#ifndef STREAMS_H
#define STREAMS_H

#include "Errors.h"
#include <stdio.h>
#include <string>

namespace resilientjson::streams {

using namespace error;

/**
 * @class InputStream
 * @brief An abstract class that defines an interface for input streams.
 *
 * This class serves as a base class that provides a standard interface for
 * reading data from various types of input sources, with functionality to
 * read bytes, lines, and manage the end-of-file status. It facilitates the
 * implementation of different input stream types and ensures consistent
 * behavior across them.
 */
class InputStream
{
	public:
		virtual 		~InputStream() = default;
		virtual Result<size_t> read(void *buffer, size_t size) = 0;
		virtual Result<uint8_t> readByte()
						{
							uint8_t byte;
							auto result = read(&byte,1);
							if (result) {
								return byte;
							} else {
								return result.error();
							}
						}
		virtual bool 	eof() const = 0;
		virtual void 	close()
						{
						}
};

/**
 * @class PushBackInputStream
 * @brief An abstract class which extends the input stream interface
 * to provide pushing bytes back
 *
 * This class serves as a base class for any standard interface that
 * extends the InputStream class for pushing back characters. Each interface
 * promises to be able to handle only one byte; more than one byte may
 * return an error.
 *
 * This also leverages the push-back facility to provide a standard way to
 * read a line of text until we reach the line end separator or EOF.
 */
class PushBackInputStream : public InputStream
{
	public:
		virtual ErrorResult push(uint8_t byte) = 0;

		virtual Result<std::string> readLine();
};

/**
 * @class BufferedInputStream
 * @brief A specialized input stream that buffers data for optimized reading.
 *
 * BufferedInputStream wraps another InputStream and provides buffering capabilities,
 * minimizing the number of read operations by storing data into an internal buffer.
 * It supports operations such as reading bytes, reading lines, handling end-of-file status,
 * and pushing bytes back into the stream for reprocessing.
 *
 * This class is particularly useful in scenarios where frequent small read operations
 * need to be optimized by reducing the number of interactions with the underlying input stream.
 */
class BufferedInputStream: public PushBackInputStream
{
	public:
						BufferedInputStream(InputStream &is, size_t reserve = 4096) : input(is)
						{
							bufStart = 0;
							bufEnd = 0;
							bufferSize = reserve;
							buf = std::make_unique<uint8_t[]>(bufferSize);

							pushPos = 0;
						}

						~BufferedInputStream() override = default;

		Result<size_t>	read(void *buffer, size_t size) override;
		Result<uint8_t> readByte() override;

		bool 			eof() const override;
		void 			close() override
						{
							input.close();
						}

		ErrorResult		push(uint8_t byte) override
						{
							if (pushPos >= pushSize) return Error::pushBackOverflow;
							pushStack[pushPos++] = byte;
							return Success;
						}

		/**
		 * Resets the internal state of this buffered stream.
		 * For readers (such as SocketClient) which can be
		 * reused, this allows us to reset our state when a
		 * socket (or other InputStream) is reset.
		 */
		void			reset()
						{
							bufStart = 0;
							bufEnd = 0;
							pushPos = 0;
						}
	private:
		InputStream		&input;

		size_t			bufStart;
		size_t			bufEnd;
		size_t			bufferSize;
		std::unique_ptr<uint8_t[]> buf;

		static constexpr size_t pushSize = 8;

		uint8_t			pushPos;
		uint8_t			pushStack[pushSize];
};

/**
 * @class OutputStream
 * @brief An abstract class that defines an interface for output streams.
 *
 * This class provides a standard interface for writing data to various types
 * of output destinations. It supports writing blocks of data, flushing pending
 * output, and closing the stream. Derived classes are expected to provide
 * specific implementations for writing and managing output behavior.
 */
class OutputStream
{
	public:
		virtual 		~OutputStream() = default;
		virtual ErrorResult write(const void *buffer, size_t size) = 0;

		virtual ErrorResult flush()
						{
							return Success;
						}

		virtual void 	close()
						{
						}
};

class FileInputStream : public InputStream
{
	public:
						FileInputStream(FILE *f) : file(f)
						{
						}
		virtual 		~FileInputStream()
						{
							close();
						}

		Result<size_t>	read(void *buffer, size_t size) override
						{
							ssize_t len = fread(buffer,1,size,file);
							if (len <= 0) {
								return Error::eof;
							} else {
								return len;
							}
						}
		Result<uint8_t>	readByte() override
						{
							int c = fgetc(file);
							if (c < 0) return Error::eof;
							return (uint8_t) c;
						}

		bool		 	eof() const override
						{
							return feof(file);
						}
		void		 	close() override
						{
							fclose(file);
							file = nullptr;
						}
	private:
		FILE *file;
};

class StringInputStream : public PushBackInputStream
{
	public:
						StringInputStream(const std::string &str) : string(str)
						{
							pos = 0;
						}
						~StringInputStream() = default;

		Result<size_t>	read(void *buffer, size_t size) override
						{
							size_t len = string.length() - pos;
							if (len > size) len = size;
							memcpy(buffer, string.c_str() + pos, len);
							pos += len;
							if (len == 0) return Error::eof;
							return len;
						}

		Result<uint8_t>	readByte() override
						{
							if (pos >= string.length()) return Error::eof;
							return string[pos++];
						}
		bool			eof() const override
						{
							return pos >= string.length();
						}

		ErrorResult		push(uint8_t byte) override
						{
							if (pos > 0) --pos;
							return Success;
						}

	private:
		std::string		string;
		ssize_t			pos;
};

}

#endif //STREAMS_H
