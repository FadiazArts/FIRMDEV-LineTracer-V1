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

class AppController {
public:
    void init();
    void loop();

private:
    String payload;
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
