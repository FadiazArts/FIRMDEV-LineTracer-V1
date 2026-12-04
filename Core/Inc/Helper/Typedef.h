/*
 * Typedef.h
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_HELPER_TYPEDEF_H_
#define INC_HELPER_TYPEDEF_H_

#include <stdint.h>

typedef uint8_t UInt8;
typedef uint16_t UInt16;
typedef uint32_t UInt32;

typedef int8_t Int8;
typedef int16_t Int16;
typedef int32_t Int32;

#define constrain(x,min,max) ((x > max) ? ((x < min) ? min : max) : x)

#endif /* INC_HELPER_TYPEDEF_H_ */
