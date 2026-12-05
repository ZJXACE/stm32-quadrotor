#ifndef __APP_RECEIVE_DATA_H__
#define __APP_RECEIVE_DATA_H__

#include "main.h"
#include "APP_freertos_task.h"
#include "Com_debug.h"


//帧头
//宏定义帧头校验的值
#define FRAME_HEAD_CHECK_1 'Z'
#define FRAME_HEAD_CHECK_2 'J'
#define FRAME_HEAD_CHECK_3 'X'




//结构体接收数据
typedef struct //发送给飞机的数据指令包or信号?
{
    //油门
    int16_t thr;
    //偏航
    int16_t yaw;
    //俯仰
    int16_t pitch;
    //滚转
    int16_t roll;
    //关机
    uint8_t Shutdown;//0:不关机,1:关机
    //定高
    uint16_t Fix_Height;//1定高
}Remote_Data;

extern Remote_Data remote_data;
//油门解锁初始状态值Free
extern Thr_state thr_state;

//定义最大尝试次数
#define MAX_RECEIVE_TRY_TIMES 5 //最大尝试次数为5次

/**
 * @brief 接收获取的数据包
 * 
 * @return uint8_t 0:成功,1:失败
 */
uint8_t App_Receive_Data(void);


//处理连接状态函数
void App_process_connection_state(uint8_t res);

//处理远程关机操作
void App_process_shutdown(void);

//处理状态机
void App_process_state_machine(void);

//空闲解锁函数(待定)
uint8_t App_unlock(void);

#endif

