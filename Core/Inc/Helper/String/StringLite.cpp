/*
 * StringLite.cpp
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#include "StringLite.h"
#include <stdio.h>
#include <stdarg.h>

String::String(const char *src) :
		len(0)
{
	buffer[0] = 0;
	if (src) {
		CopyBounded(src, (UInt16)strlen(src));
	}
}

void String::Clear() noexcept
{
	buffer[0] = 0;
	len = 0;
}

UInt16 String::CopyBounded(const char *src, UInt16 length)
{
	UInt16 copyLength = (length > MaxCapacity) ? (UInt16)MaxCapacity : length;
	if (!src) copyLength = 0;

	if (copyLength > 0) {
		memmove(buffer, src, copyLength);
	}

	buffer[copyLength] = 0;
	len = (UInt8)copyLength;

	return copyLength;
}

String &String::Copy(const char *cstr, UInt16 length) noexcept
{
	if (!cstr) return *this;

	CopyBounded(cstr, length);
	return *this;
}

String &String::operator=(const char *rhs)
{
	if (!rhs) {
		Clear();
		return *this;
	}

	CopyBounded(rhs, (UInt16)strlen(rhs));
	return *this;
}

String &String::operator+=(const char *rhs)
{
	return Append(rhs);
}

String &String::operator+=(const String &rhs)
{
	return Append(rhs.c_str());
}

String &String::operator+=(char c)
{
	return Append(c);
}

String &String::operator+=(float value)
{
	return Append(value);
}

String &String::Append(char c)
{
	if (len >= MaxCapacity) return *this;

	buffer[len]     = c;
	buffer[len + 1] = 0;
	len++;

	return *this;
}

String &String::Append(const char *s)
{
	if (!s) return *this;

	UInt16 rhsLength  = (UInt16)strlen(s);
	UInt16 spaceLeft  = (UInt16)(MaxCapacity - len);
	UInt16 copyLength = (rhsLength > spaceLeft) ? spaceLeft : rhsLength;

	if (copyLength > 0) {
		memcpy(buffer + len, s, copyLength);
		len += copyLength;
		buffer[len] = 0;
	}

	return *this;
}

UInt16 String::AppendDigits(unsigned long value, UInt8 base)
{
	if (base < 2)  base = 2;
	if (base > 36) base = 36;

	char temp[32];
	UInt8 count = 0;

	if (value == 0) {
		temp[count++] = '0';
	} else {
		while (value > 0 && count < sizeof(temp)) {
			UInt8 digit = (UInt8)(value % base);
			temp[count++] = (char)((digit < 10) ? ('0' + digit) : ('a' + digit - 10));
			value /= base;
		}
	}

	UInt16 written = 0;
	while (count > 0) {
		if (len >= MaxCapacity) break;
		buffer[len++] = temp[--count];
		written++;
	}
	buffer[len] = 0;

	return written;
}

String &String::Append(int value, UInt8 base)
{
	return Append((long)value, base);
}

String &String::Append(unsigned int value, UInt8 base)
{
	return Append((unsigned long)value, base);
}

String &String::Append(long value, UInt8 base)
{
	if (value < 0) {
		Append('-');
		AppendDigits((unsigned long)(-(value + 1)) + 1, base);
	} else {
		AppendDigits((unsigned long)value, base);
	}

	return *this;
}

String &String::Append(unsigned long value, UInt8 base)
{
	AppendDigits(value, base);
	return *this;
}

String &String::Append(float value, UInt8 decimals)
{
	if (decimals > 6) decimals = 6;

	if (value < 0.0f) {
		Append('-');
		value = -value;
	}

	UInt32 whole = (UInt32)value;
	AppendDigits(whole, 10);

	if (decimals > 0) {
		Append('.');

		float fraction = value - (float)whole;
		UInt32 scale = 1;
		for (UInt8 i = 0; i < decimals; i++) {
			fraction *= 10.0f;
			scale *= 10;
		}

		UInt32 frac = (UInt32)(fraction + 0.5f);
		if (frac >= scale) frac = scale - 1;

		UInt32 divisor = scale / 10;
		for (UInt8 i = 0; i < decimals; i++) {
			UInt8 digit = (UInt8)((frac / divisor) % 10);
			Append((char)('0' + digit));
			divisor /= 10;
			if (divisor == 0) break;
		}
	}

	return *this;
}

char String::At(UInt16 index) const
{
	if (index >= len) return 0;

	return buffer[index];
}

char String::operator[](UInt16 index) const
{
	return At(index);
}

UInt8 String::Equals(const char *rhs) const
{
	if (!rhs) return 0;

	return (strcmp(buffer, rhs) == 0) ? 1 : 0;
}

UInt8 String::Equals(const String &rhs) const
{
	return Equals(rhs.c_str());
}

UInt8 String::EqualsIgnoreCase(const char *rhs) const
{
	if (!rhs) return 0;

	UInt16 i = 0;
	while (buffer[i] && rhs[i]) {
		char a = buffer[i];
		char b = rhs[i];

		if (a >= 'A' && a <= 'Z') a = (char)(a + ('a' - 'A'));
		if (b >= 'A' && b <= 'Z') b = (char)(b + ('a' - 'A'));

		if (a != b) return 0;
		i++;
	}

	return (buffer[i] == rhs[i]) ? 1 : 0;
}

Int8 String::Compare(const char *rhs) const
{
	if (!rhs) return 1;

	Int16 result = (Int16)strcmp(buffer, rhs);
	if (result < 0) return -1;
	if (result > 0) return 1;
	return 0;
}

Int32 String::ToInt(Int8 *ok) const
{
	if (ok) *ok = 0;

	if (len == 0) return 0;

	const char *p = buffer;
	UInt8 negative = 0;

	while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;

	if (*p == '+' || *p == '-') {
		negative = (*p == '-') ? 1 : 0;
		p++;
	}

	UInt8 hasDigit = 0;
	Int32 result = 0;

	while (*p >= '0' && *p <= '9') {
		result = result * 10 + (*p - '0');
		p++;
		hasDigit = 1;
	}

	if (!hasDigit) return 0;
	if (ok) *ok = 1;

	return negative ? -result : result;
}

UInt32 String::ToUInt(Int8 *ok) const
{
	if (ok) *ok = 0;

	if (len == 0) return 0;

	const char *p = buffer;
	while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
	if (*p == '+') p++;

	UInt8 hasDigit = 0;
	UInt32 result = 0;

	while (*p >= '0' && *p <= '9') {
		result = result * 10 + (UInt32)(*p - '0');
		p++;
		hasDigit = 1;
	}

	if (!hasDigit) return 0;
	if (ok) *ok = 1;

	return result;
}

float String::ToFloat(Int8 *ok) const
{
	if (ok) *ok = 0;

	if (len == 0) return 0.0f;

	const char *p = buffer;
	while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;

	UInt8 negative = 0;
	if (*p == '+' || *p == '-') {
		negative = (*p == '-') ? 1 : 0;
		p++;
	}

	UInt8 hasDigit = 0;
	float result = 0.0f;

	while (*p >= '0' && *p <= '9') {
		result = result * 10.0f + (float)(*p - '0');
		p++;
		hasDigit = 1;
	}

	if (*p == '.') {
		p++;
		float scale = 0.1f;
		while (*p >= '0' && *p <= '9') {
			result += (float)(*p - '0') * scale;
			scale *= 0.1f;
			p++;
			hasDigit = 1;
		}
	}

	if (!hasDigit) return 0.0f;
	if (ok) *ok = 1;

	return negative ? -result : result;
}

String &String::Trim()
{
	if (len == 0) return *this;

	UInt16 start = 0;
	while (start < len && (buffer[start] == ' ' || buffer[start] == '\t' ||
						   buffer[start] == '\n' || buffer[start] == '\r')) {
		start++;
	}

	UInt16 end = len;
	while (end > start && (buffer[end - 1] == ' ' || buffer[end - 1] == '\t' ||
						   buffer[end - 1] == '\n' || buffer[end - 1] == '\r')) {
		end--;
	}

	UInt16 newLen = end - start;
	if (start > 0 && newLen > 0) {
		memmove(buffer, buffer + start, newLen);
	}

	buffer[newLen] = 0;
	len = (UInt8)newLen;

	return *this;
}

String &String::ToUpper()
{
	for (UInt16 i = 0; i < len; i++) {
		if (buffer[i] >= 'a' && buffer[i] <= 'z') {
			buffer[i] = (char)(buffer[i] - ('a' - 'A'));
		}
	}

	return *this;
}

String &String::ToLower()
{
	for (UInt16 i = 0; i < len; i++) {
		if (buffer[i] >= 'A' && buffer[i] <= 'Z') {
			buffer[i] = (char)(buffer[i] + ('a' - 'A'));
		}
	}

	return *this;
}

Int16 String::IndexOf(char c) const
{
	for (UInt16 i = 0; i < len; i++) {
		if (buffer[i] == c) return (Int16)i;
	}

	return -1;
}

Int16 String::IndexOf(const char *s) const
{
	if (!s || *s == 0) return -1;

	UInt16 sLen = (UInt16)strlen(s);
	if (sLen > len) return -1;

	for (UInt16 i = 0; i + sLen <= len; i++) {
		if (memcmp(buffer + i, s, sLen) == 0) return (Int16)i;
	}

	return -1;
}

String String::Substring(UInt16 start, UInt16 length) const
{
	String result;

	if (start >= len) return result;

	UInt16 available = (UInt16)(len - start);
	UInt16 take = (length > available) ? available : length;

	result.CopyBounded(buffer + start, take);

	return result;
}

UInt8 String::StartsWith(const char *prefix) const
{
	if (!prefix) return 0;

	UInt16 prefixLen = (UInt16)strlen(prefix);
	if (prefixLen > len) return 0;

	return (memcmp(buffer, prefix, prefixLen) == 0) ? 1 : 0;
}

UInt8 String::EndsWith(const char *suffix) const
{
	if (!suffix) return 0;

	UInt16 suffixLen = (UInt16)strlen(suffix);
	if (suffixLen > len) return 0;

	return (memcmp(buffer + (len - suffixLen), suffix, suffixLen) == 0) ? 1 : 0;
}

UInt16 String::Format(const char *fmt, ...)
{
	if (!fmt) return 0;

	va_list args;
	va_start(args, fmt);
	int written = vsnprintf(buffer, sizeof(buffer), fmt, args);
	va_end(args);

	if (written < 0) {
		buffer[0] = 0;
		len = 0;
		return 0;
	}

	if (written > MaxCapacity) {
		len = MaxCapacity;
	} else {
		len = (UInt8)written;
	}

	return len;
}

UInt8 operator==(const char *lhs, const String &rhs)
{
	return rhs.Equals(lhs);
}

UInt8 operator==(const String &lhs, const char *rhs)
{
	return lhs.Equals(rhs);
}

UInt8 operator==(const String &lhs, const String &rhs)
{
	return lhs.Equals(rhs);
}

UInt8 operator!=(const char *lhs, const String &rhs)
{
	return rhs.Equals(lhs) ? 0 : 1;
}

UInt8 operator!=(const String &lhs, const char *rhs)
{
	return lhs.Equals(rhs) ? 0 : 1;
}

UInt8 operator!=(const String &lhs, const String &rhs)
{
	return lhs.Equals(rhs) ? 0 : 1;
}
