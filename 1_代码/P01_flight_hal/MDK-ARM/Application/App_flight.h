#ifndef __APP_FLIGHT_H__
#define __APP_FLIGHT_H_

#include "main.h"
#include "Int_Mpu6050.h"
#include "Com_config.h"
#include "Com_Debug.h"
#include "Common_Filter.h"
#include "math.h"

/**
 * @brief 根据mpu6050测量的数据获取欧拉角
 * 
 */
void App_Flight_Get_Euler_Angle(void);



#endif

