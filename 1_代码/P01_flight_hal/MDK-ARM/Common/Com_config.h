#ifndef __COM_CONFIG_H__
#define __COM_CONFIG_H__

#include <stdint.h>

//遥控器连接状态
typedef enum
{
    REMOTE_CONTROL_CONNECTED = 0,
    REMOTE_CONTROL_DISCONNECTED = 1,
}RemoteControl_Status;

//飞机飞行状态
typedef enum
{
    IDLE = 0,//空闲状态
    FLIGHT = 1,//飞行状态
    Fix_Height = 2,//固定高度状态
    Error = 3,//错误状态
}Plane_Status;

//油门解锁状态
typedef enum
{
    FREE,
    MAX,
    LEVEL_MAX,
    MIN,
    UNLOCK,
}Thr_state;

//陀螺仪数据结构体_三轴加速度
typedef struct
{
    int16_t Acc_X;//往前是正
    int16_t Acc_Y;//朝左加速度为正
    int16_t Acc_Z;//朝上加速度为正
}Acc_Struct;

//陀螺仪数据结构体_三轴角速度
typedef struct
{
    int16_t Gy_X;//往右飞是正,表示横滚角
    int16_t Gy_Y;//往前飞是正,表示俯仰角
    int16_t Gy_Z;//逆时针为正,表示偏航角
}Gy_Struct;

//读取角速度结构体和加速度结构体的结构体
typedef struct
{
    Acc_Struct Acc;
    Gy_Struct Gy;
}Gyro_Acc_Struct;

//解算得到的欧拉角结构体
typedef struct
{
    float yaw;
    float pitch;
    float roll;
}Euler_Struct;


#endif

