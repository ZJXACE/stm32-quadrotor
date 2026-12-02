#ifndef __INT_IP5305T_H
#define __INT_IP5305T_H

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"

//电源管理任务
void Int_IP5305T_Start(void);

//电源关机
void Int_IP5305T_Shutdown(void);

#endif

