/**
 * @file Errors.h
 * @author William Woody
 * @date 7/4/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief Errors.h brief summary
 *
 * Fuller description of what this does
 */

#ifndef ERRORS_H
#define ERRORS_H

#include <stdexcept>
#include <stdint.h>
#include <variant>
#include <string>

namespace resilientjson::error {

/**
 * @brief Error codes
 *
 * This is the master list of all the error codes in our system, grouped
 * by functional area.
 *
 * This is the complete list of all possible error codes. When we have a
 * method which may return a complex object or an alternate value--such as a
 * read method which may return either an error or a value (such the number
 * of read objets), this returns a Result, defined below.
 *
 * Note that the results object may also return an optional value along with
 * an indicator as to the type of error is attached.
 */
enum class Error : int16_t
{
	/// Internally this is never returned by any of our CodeAgent processing
	/// code. However, it's necessary to reserve 0 to mean 'not an error' for
	/// Swift interoperability.

	success = 0,

	/*
	 *	Network errors
	 */

	eof,						///< End of File
	unimplemented,				///< Function not implemented
	pushBackOverflow,			///< Attempt to push on InputStream failed
	resolveFailure,				///< getaddrhost failed
	socketFailure,				///< socket failed
	connectFailure,				///< connect failed
	sslCtxFailure,				///< SSL_CTX_new failed
	sslNewFailure,				///< SSL_new failed
	sslSetFdFailure,			///< SSL assign file descriptor failed
	sslConnectFailure,			///< SSL connect handshake failed
	writeFailure,				///< SSL_write or send failed
	alreadyConnected,			///< SocketClient already connected
	disconnected,				///< SocketClient disconnected
	readFailure,				///< SSL_read or recv failed
	writeSslFailure,			///< SSL_write or send failed
	readSslFailure,				///< SSL_read or recv failed
	unknownProtocol,			///< Port not provided and scheme not known
	httpMalformedHeader,		///< Malformed HTTP headers received
	httpUnexpectedEof,			///< Connection closed before content received
	httpMalformedBody,			///< HTTP response body was malformed
	httpChunkedDataError,		///< HTTP 'chunked' data format error

	/*
	 *	LLM errors
	 */

	unknownStreamFormat,		///< LLM Illegal stream format

	/*
	 *	Ollama errors
	 */

	ollamaDeleteModelNotFound,	///< Delete failed; model not found
};

/**
 * @brief Types of operating system-related errors
 *
 * This enumeration classifies errors caused by interactions with
 * the operating system or external libraries. Each error type provides
 * additional contextual information to aid in understanding and debugging.
 * These classifications indicate whether the error relates to SSL or
 * POSIX-specific issues, or if no additional error information exists.
 */
enum class OSErrorType: int16_t
{
	none,						///< No additional error information
	ssl,						///< Error was an SSL error with SSLError attached
	posix,						///< Error was a POSIX error with error attached.
};

/**
 * @brief Represents a structured error record
 *
 * This structure encapsulates detailed error information for debugging
 * and error-handling purposes. It combines a primary error code with
 * additional context about the source and specifics of the error.
 *
 * - `error` specifies the main error type categorized by the `Error` enumeration.
 * - `osErrorType` identifies whether the error is associated with SSL, POSIX,
 *   or lacks additional operating system-specific context.
 * - `osError` holds additional operating system-specific error data,
 *   such as error codes for SSL (`unsigned long`) or POSIX (`int`).
 */

struct ErrorRecord
{
	Error error;
	OSErrorType osErrorType;
	int32_t osError;			// Either POSIX or SSL error (or other codes)

	/*
	 *	Most of the time we're just returning a single code
	 */
	ErrorRecord(Error error)
	{
		this->error = error;
		osErrorType = OSErrorType::none;
		osError = 0;
	}

	/*
	 *	For the times we want to return an OS error code as well
	 */
	ErrorRecord(Error error, OSErrorType type, int32_t osError)
	{
		this->error = error;
		this->osErrorType = type;
		this->osError = osError;
	}

	/*
	 *	Format the error for debugging purposes
	 */

	std::string toString();
};


/**
 * @brief Encapsulates a result or an error
 *
 * The `Result` class is a generic container designed to encapsulate either
 * a successful result of type `T` or an error represented by the `ErrorRecord` structure.
 * It provides utilities for managing and accessing the contained data, allowing for
 * simple error handling and validation mechanisms.
 *
 * The `Result` differentiates between successful results and errors by utilizing
 * std::variant. It provides explicit casting and operator overloads for convenient access.
 *
 * Features:
 * - Constructible from either a value of type `T` or an `ErrorRecord`.
 * - Provides explicit boolean validation to check if the contained value is a success.
 * - Overloads dereference and arrow operators for accessing the value.
 * - Offers access to the encapsulated error when present.
 *
 * Use this class to handle functions or operations that can result
 * in either success (value) or failure (error), ensuring clear and
 * structured error management.
 *
 * @tparam T The type of the successful result contained within the `Result`.
 */

template<typename T> class Result
{
	public:
		Result(const T& value) : data(value) {}
		Result(T&& value) : data(std::move(value)) {}
		Result(const ErrorRecord& value) : data(value) {}
		Result(ErrorRecord&& value) : data(std::move(value)) {}

		// Error helper for standard errors without parameters
		Result(Error err) : data(ErrorRecord(err)) {}

		// Copy operations (compiler-generated are fine)
		Result(const Result&) = default;
		Result& operator=(const Result&) = default;

		// Move operations (compiler-generated are fine)
		Result(Result&&) = default;
		Result& operator=(Result&&) = default;

		// Destructor (compiler-generated is fine)
		~Result() = default;

		// Validate by coersion to boolean
		explicit operator bool() const noexcept {
			return std::holds_alternative<T>(data);
		}

		T& operator*() {
			if (std::holds_alternative<T>(data)) {
				return std::get<T>(data);
			}
			throw std::runtime_error("Expected contains error");
		}

		const T& operator*() const {
			if (std::holds_alternative<T>(data)) {
				return std::get<T>(data);
			}
			throw std::runtime_error("Expected contains error");
		}

		T* operator->() {
			if (std::holds_alternative<T>(data)) {
				return &std::get<T>(data);
			}
			throw std::runtime_error("Expected contains error");
		}

		const T* operator->() const {
			if (std::holds_alternative<T>(data)) {
				return &std::get<T>(data);
			}
			throw std::runtime_error("Expected contains error");
		}

		// Access error
		const ErrorRecord& error() const {
			if (std::holds_alternative<ErrorRecord>(data)) {
				return std::get<ErrorRecord>(data);
			}
			throw std::runtime_error("Expected contains value, not error");
		}

		ErrorRecord& error() {
			if (std::holds_alternative<ErrorRecord>(data)) {
				return std::get<ErrorRecord>(data);
			}
			throw std::runtime_error("Expected contains value, not error");
		}

	private:
		std::variant<T,ErrorRecord> data;
};

/*
 *	Void type for result; this is an empty placeholder structure, which means
 *	there is no return result.
 */

struct Void
{
};

/*
 *	For error results that don't have a value, this is a convenience
 *	declaration
 */

using ErrorResult = Result<Void>;	// So we can write ErrorResult foo() {..}
constexpr Void Success{};			// So we can write return Success;

}


#endif //ERRORS_H
