/*
 * Bit.h
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_HELPER_BIT_H_
#define INC_HELPER_BIT_H_

#define bitWrite(src, bit, value) (value ? *src |= (1 << (bit)) : *src &= ~(1 << (bit)))
#define bitRead(src, bit) (*src & (1 >> bit))

#endif /* INC_HELPER_BIT_H_ */
