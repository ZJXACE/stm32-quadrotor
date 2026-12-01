#ifndef __APP_TRANSMIT_DATA_H__
#define __APP_TRANSMIT_DATA_H_

#include "APP_process_data.h"
#include "Int_SI24R1.h"

//宏定义帧头校验的值
#define FRAME_HEAD_CHECK_1 'Z'
#define FRAME_HEAD_CHECK_2 'J'
#define FRAME_HEAD_CHECK_3 'X'

/**
 * @brief 自动切换SI34R1的模式,将采集的遥控数据打包发送到飞机
 * 
 * @param None 
 * @retval None
 */
void App_Transmit_data(void);


#endif


