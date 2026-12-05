/*
 * DisplayDriver.h
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_DRIVERS_DISPLAYDRIVER_H_
#define INC_DRIVERS_DISPLAYDRIVER_H_

#include <main.h>
#include <Helper/Typedef.h>

class SSD1315 {
public:
	static constexpr UInt8  Width          = 128;
	static constexpr UInt8  Height         = 64;
	static constexpr UInt8  Pages          = 8;
	static constexpr UInt8  Columns        = 21;
	static constexpr UInt8  Rows           = 8;
	static constexpr UInt8  DefaultAddress = 0x3C;
	static constexpr UInt32 Timeout        = 50;

	SSD1315(I2C_HandleTypeDef *hi2c, UInt8 address = DefaultAddress);

	UInt8 Init();
	UInt8 IsReady() const { return ready; }

	void Clear();
	void SetPixel(UInt8 x, UInt8 y, UInt8 on);
	void FillRect(UInt8 x, UInt8 y, UInt8 w, UInt8 h, UInt8 on);
	void InvertRect(UInt8 x, UInt8 y, UInt8 w, UInt8 h);

	void DrawChar(UInt8 x, UInt8 row, char c);
	void DrawString(UInt8 x, UInt8 row, const char *text);

	void DrawText(UInt8 column, UInt8 row, const char *text) { DrawString((UInt8)(column * 6), row, text); }
	void InvertRow(UInt8 row) { InvertRect(0, (UInt8)(row * 8), Width, 8); }

	UInt8 Flush();
	void ForceFullFlush();

private:
	I2C_HandleTypeDef *hi2c;
	UInt16 address;
	UInt8 ready;
	UInt8 buffer[Width * Pages];
	UInt32 pageHash[Pages];
	UInt8 pageValid;

	UInt8 Command(const UInt8 *commands, UInt16 length);
	void Recover();
	static UInt32 Hash(const UInt8 *bytes, UInt16 length);
};

#endif
