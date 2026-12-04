/*
 * String.h
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_HELPER_STRING_STRINGLITE_H_
#define INC_HELPER_STRING_STRINGLITE_H_

#include <string.h>
#include <cstdlib>
#include <Helper/Typedef.h>

class String {
public:
	String(const char *cstr = NULL);
	~String();

	void init() noexcept;
	void release() noexcept;
	UInt8 reserve(UInt16 len);
	void clear() noexcept;

	String &copy(const char *cstr, UInt16 length) noexcept;
	String &operator=(const char* rhs);
	String &operator=(String &rhs);
	String &operator=(String &&rhs);
	String &operator+=(const char *rhs);
	String &operator+=(String &rhs);
	String &operator+=(String &&rhs);

	const char* c_str() const { return buffer ? buffer : ""; }

private:
	char *buffer;
	UInt16 len;
	UInt16 capacity;


};


#endif /* INC_HELPER_STRING_STRINGLITE_H_ */
