/*
 * AppController.h
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_APP_APPCONTROLLER_H_
#define INC_APP_APPCONTROLLER_H_

#ifdef __cplusplus

#include <Bit.h>
#include <Typedef.h>
#include <String/StringLite.h>

#include <ButtonDriver.h>
#include <BuzzerDriver.h>
#include <MultiplexerDriver.h>
#include <MotorDriver.h>
#include <StorageDriver.h>
#include <VoltageSensorDriver.h>

#include <DisplayManagementService.h>
#include <LineDetectorService.h>
#include <StorageManagementService.h>

class AppController {
public:
	void init();
	void loop();

private:
	static constexpr UInt16 EepromAddress = 0x50;
	static constexpr UInt32 SampleTimerPeriod = 6400;
	static constexpr UInt8 LineSensorCount = 16;

	BuzzerDriver buzzer;
	Button btn1;
	Button btn2;
	Button btn3;
	Button btn4;
	Button btn5;
	Button btn6;
	CD74HC4067 mux;
	LineDetectorService lineDetector;
	StorageDriver storage;
	StorageManagementService storageManagement;

	Int8 clickToneIndex;

	Int8 loadClickTone();
	void onButtonClick();

public:
	AppController();
};

#endif

#ifdef __cplusplus
extern "C" {
#endif

void App_Init(void);
void App_Loop(void);

#ifdef __cplusplus
}
#endif

#endif /* INC_APP_APPCONTROLLER_H_ */
