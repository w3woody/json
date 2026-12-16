/**
 * @file Errors.cpp
 * @author William Woody
 * @date 7/4/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief Errors.cpp brief summary
 *
 * Fuller description of what this does
 */

#include "Errors.h"

namespace resilientjson::error {


std::string ErrorRecord::toString()
{
	std::string ret;

	switch (error) {
		case Error::success:
			ret = "Success (And you should not see this.)";
			break;
		case Error::eof:
			ret = "EOF";
			break;
		case Error::unimplemented:
			ret = "Unimplemented";
			break;
		case Error::pushBackOverflow:
			ret = "Overflow in push back stream buffer";
			break;
		case Error::resolveFailure:
			ret = "Function getaddrhost() failed to resolve to IP address";
			break;
		case Error::socketFailure:
			ret = "Function socket() failed to open an Internet socket";
			break;
		case Error::connectFailure:
			ret = "Function connect() failed to open an Internet connection";
			break;
		case Error::sslCtxFailure:
			ret = "OpenSSL function SSL_CTX_new failed";
			break;
		case Error::sslNewFailure:
			ret = "OpenSSL function SSL_new failed";
			break;
		case Error::sslSetFdFailure:
			ret = "OpenSSL function SSL_set_fd failed";
			break;
		case Error::sslConnectFailure:
			ret = "OpenSSL connection handshake failed";
			break;
		case Error::writeFailure:
			ret = "Function write() failed";
			break;
		case Error::alreadyConnected:
			ret = "Socket is already connected";
			break;
		case Error::disconnected:
			ret = "Socket was disconnected";
			break;
		case Error::readFailure:
			ret = "Function read() failed";
			break;
		case Error::writeSslFailure:
			ret = "OpenSSL function SSL_write() failed";
			break;
		case Error::readSslFailure:
			ret = "OpenSSL function SSL_read() failed";
			break;
		case Error::unknownProtocol:
			ret = "The specified protocol was unknown and could determine port or SSL status";
			break;
		case Error::httpMalformedHeader:
			ret = "The HTTP header was malformed";
			break;
		case Error::httpUnexpectedEof:
			ret = "HTTP received an uexpected EOF";	// TODO: Where is this?
			break;
		case Error::httpMalformedBody:
			ret = "HTTP body appears malformed";
			break;
		case Error::httpChunkedDataError:
			ret = "HTTP chunked data appears malformed";
			break;

		case Error::unknownStreamFormat:
			ret = "LLM Encountered an unknown streaming format";
			break;

		case Error::ollamaDeleteModelNotFound:
			ret = "Ollama cannot remove model: model not found";
			break;
	}

	if (osErrorType == OSErrorType::posix) {
		ret = ret + ": POSIX error code " + std::to_string(osError);
	} else if (osErrorType == OSErrorType::ssl) {
		ret = ret + ": SSL error code " + std::to_string(osError);
	}

	return ret;
}

}
