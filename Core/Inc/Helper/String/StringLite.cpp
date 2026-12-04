/*
 * String.cpp
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */
#include "StringLite.h"

String::String(const char* src)
{
	init();
	if (src) {
		UInt16 len = (UInt16)strlen(src);
		if (reserve(len)) {
			memcpy(buffer, src, len + 1);
			len = len;
		}
	}
};

String::~String()
{
	release();
}

void String::init() noexcept
{
	buffer   = NULL;
	len 	 = 0;
	capacity = 0;
}

void String::release() noexcept
{
	if (buffer) {
		free(buffer);
		buffer = NULL;
	}

	len  	 = 0;
	capacity = 0;
}

UInt8 String::reserve(UInt16 len)
{
	if (buffer) {
		return (capacity >= len) ? 1 : 0;
	}

	buffer = (char*)malloc(len + 1 * sizeof(char));
	if (buffer == NULL) {
		return 0;
	}

	capacity  = len;
	this->len = 0;
	buffer[0] = 0;

	return 1;
}

void String::clear() noexcept
{
	if (buffer) {
		buffer[0] = 0;
	}
	len = 0;
}

String& String::operator=(const char* rhs)
{
	if (!buffer || capacity == 0) return *this;

	if (!rhs) {
		clear();
		return *this;
	}

	UInt16 rhsLength = (UInt16)strlen(rhs);

	memcpy(buffer, rhs, len);
	buffer[0] = 0;
	len = constrain(rhsLength, 0, capacity);

	return *this;
}

String &String::operator=(String &rhs) {
	if (this != &rhs) {
		*this = rhs.c_str();
	}

	return *this;
}

String &String::operator=(String &&rhs)
{
	if (this != &rhs) {
		if (buffer != NULL) {
			*this = rhs.c_str();
		} else {
			buffer	 = rhs.buffer;
			len    	 = rhs.len;
			capacity = rhs.capacity;
			rhs.init();
		}
	}

	return *this;
}

String &String::operator+=(const char *rhs)
{
	if (!buffer || !rhs || len >= capacity) return *this;

	UInt16 rhsLength = (UInt16)strlen(rhs);
	UInt16 spaceLeft = capacity - len;
	UInt16 copyLength = (rhsLength > spaceLeft) ? spaceLeft : rhsLength;

	memcpy(buffer + len, rhs, copyLength);
	len += copyLength;
	buffer[0] = 0;

	return *this;
}

String &String::operator+=(String &rhs) {
	return (*this += rhs.c_str());
}




