/*
 * DisplayDriver.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#include <DisplayDriver.h>
#include <Helper/Font6x8.h>
#include <string.h>

namespace {
	const UInt8 ControlCommand = 0x00;
	const UInt8 ControlData    = 0x40;

	const UInt8 InitSequence[] = {
		0xAE,
		0xD5, 0x80,
		0xA8, 0x3F,
		0xD3, 0x00,
		0x40,
		0x8D, 0x14,
		0x20, 0x00,
		0xA1,
		0xC8,
		0xDA, 0x12,
		0x81, 0xCF,
		0xD9, 0xF1,
		0xDB, 0x30,
		0x2E,
		0xA4,
		0xA6,
		0xAF
	};
}

SSD1315::SSD1315(I2C_HandleTypeDef *hi2c, UInt8 address) :
		hi2c(hi2c),
		address((UInt16)(address << 1)),
		ready(0),
		pageValid(0)
{
	memset(buffer, 0, sizeof(buffer));
	memset(pageHash, 0, sizeof(pageHash));
}

UInt8 SSD1315::Command(const UInt8 *commands, UInt16 length)
{
	return HAL_I2C_Mem_Write(hi2c, address, ControlCommand, I2C_MEMADD_SIZE_8BIT,
							 (UInt8 *)commands, length, Timeout) == HAL_OK;
}

void SSD1315::Recover()
{
	HAL_I2C_DeInit(hi2c);
	HAL_I2C_Init(hi2c);
	pageValid = 0;
}

UInt8 SSD1315::Init()
{
	if (HAL_I2C_IsDeviceReady(hi2c, address, 3, Timeout) != HAL_OK) {
		Recover();
		if (HAL_I2C_IsDeviceReady(hi2c, address, 3, Timeout) != HAL_OK) {
			ready = 0;
			return 0;
		}
	}

	ready = Command(InitSequence, sizeof(InitSequence));
	pageValid = 0;
	Clear();
	if (ready) Flush();
	return ready;
}

void SSD1315::Clear()
{
	memset(buffer, 0, sizeof(buffer));
}

void SSD1315::SetPixel(UInt8 x, UInt8 y, UInt8 on)
{
	if (x >= Width || y >= Height) return;
	UInt8 &cell = buffer[(y / 8) * Width + x];
	UInt8 bit = (UInt8)(1U << (y % 8));
	cell = on ? (UInt8)(cell | bit) : (UInt8)(cell & ~bit);
}

void SSD1315::FillRect(UInt8 x, UInt8 y, UInt8 w, UInt8 h, UInt8 on)
{
	for (UInt16 yy = y; yy < (UInt16)y + h && yy < Height; yy++) {
		for (UInt16 xx = x; xx < (UInt16)x + w && xx < Width; xx++) {
			SetPixel((UInt8)xx, (UInt8)yy, on);
		}
	}
}

void SSD1315::InvertRect(UInt8 x, UInt8 y, UInt8 w, UInt8 h)
{
	for (UInt16 yy = y; yy < (UInt16)y + h && yy < Height; yy++) {
		for (UInt16 xx = x; xx < (UInt16)x + w && xx < Width; xx++) {
			buffer[(yy / 8) * Width + xx] ^= (UInt8)(1U << (yy % 8));
		}
	}
}

void SSD1315::DrawChar(UInt8 x, UInt8 row, char c)
{
	if (row >= Pages || x >= Width) return;
	if (c < Font6x8::First || c > Font6x8::Last) c = '?';

	const UInt8 *glyph = Font6x8::Glyphs[c - Font6x8::First];
	UInt8 *cell = &buffer[row * Width + x];

	for (UInt8 i = 0; i < Font6x8::Width && (UInt16)x + i < Width; i++) {
		cell[i] = (i < Font6x8::GlyphBytes) ? glyph[i] : 0x00;
	}
}

void SSD1315::DrawString(UInt8 x, UInt8 row, const char *text)
{
	if (text == NULL) return;
	while (*text && x < Width) {
		DrawChar(x, row, *text++);
		x = (UInt8)(x + Font6x8::Width);
	}
}

UInt32 SSD1315::Hash(const UInt8 *bytes, UInt16 length)
{
	UInt32 h = 2166136261UL;
	for (UInt16 i = 0; i < length; i++) {
		h ^= bytes[i];
		h *= 16777619UL;
	}
	return h;
}

void SSD1315::ForceFullFlush()
{
	pageValid = 0;
}

UInt8 SSD1315::Flush()
{
	if (!ready) return 0;

	for (UInt8 page = 0; page < Pages; page++) {
		const UInt8 *data = &buffer[page * Width];
		UInt32 h = Hash(data, Width);
		if ((pageValid & (1U << page)) && pageHash[page] == h) continue;

		const UInt8 window[] = { 0x21, 0, (UInt8)(Width - 1), 0x22, page, page };
		if (!Command(window, sizeof(window)) ||
			HAL_I2C_Mem_Write(hi2c, address, ControlData, I2C_MEMADD_SIZE_8BIT,
							  (UInt8 *)data, Width, Timeout) != HAL_OK) {
			Recover();
			return 0;
		}

		pageHash[page] = h;
		pageValid = (UInt8)(pageValid | (1U << page));
	}
	return 1;
}
