/*
 * StringLite.h
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_HELPER_STRING_STRINGLITE_H_
#define INC_HELPER_STRING_STRINGLITE_H_

#include <string.h>
#include <stddef.h>
#include <Helper/Typedef.h>

class String {
public:
	static constexpr UInt8 MaxCapacity = 21;

	String(const char *cstr = NULL);

	void Clear() noexcept;

	String &Copy(const char *cstr, UInt16 length) noexcept;
	String &operator=(const char *rhs);
	String &operator+=(const char *rhs);
	String &operator+=(const String &rhs);
	String &operator+=(char c);
	String &operator+=(float value);

	String &Append(char c);
	String &Append(const char *s);
	String &Append(int value, UInt8 base = 10);
	String &Append(unsigned int value, UInt8 base = 10);
	String &Append(long value, UInt8 base = 10);
	String &Append(unsigned long value, UInt8 base = 10);
	String &Append(float value, UInt8 decimals = 2);

	UInt16 Length() const { return len; }
	UInt16 Capacity() const { return MaxCapacity; }
	UInt8 IsEmpty() const { return (len == 0) ? 1 : 0; }

	char At(UInt16 index) const;
	char operator[](UInt16 index) const;

	const char *c_str() const { return buffer; }
	char *Data() { return buffer; }
	const char *Data() const { return buffer; }

	UInt8 Equals(const char *rhs) const;
	UInt8 Equals(const String &rhs) const;
	UInt8 EqualsIgnoreCase(const char *rhs) const;
	Int8 Compare(const char *rhs) const;

	Int32 ToInt(Int8 *ok = NULL) const;
	UInt32 ToUInt(Int8 *ok = NULL) const;
	float ToFloat(Int8 *ok = NULL) const;

	String &Trim();
	String &ToUpper();
	String &ToLower();

	Int16 IndexOf(char c) const;
	Int16 IndexOf(const char *s) const;

	String Substring(UInt16 start, UInt16 length) const;

	UInt8 StartsWith(const char *prefix) const;
	UInt8 EndsWith(const char *suffix) const;

	UInt16 Format(const char *fmt, ...) __attribute__((format(printf, 2, 3)));

	char *begin() { return buffer; }
	char *end() { return buffer + len; }
	const char *begin() const { return buffer; }
	const char *end() const { return buffer + len; }

private:
	char buffer[MaxCapacity + 1];
	UInt8 len;

	UInt16 CopyBounded(const char *src, UInt16 length);
	UInt16 AppendDigits(unsigned long value, UInt8 base);
};

UInt8 operator==(const char *lhs, const String &rhs);
UInt8 operator==(const String &lhs, const char *rhs);
UInt8 operator==(const String &lhs, const String &rhs);
UInt8 operator!=(const char *lhs, const String &rhs);
UInt8 operator!=(const String &lhs, const char *rhs);
UInt8 operator!=(const String &lhs, const String &rhs);

#endif
