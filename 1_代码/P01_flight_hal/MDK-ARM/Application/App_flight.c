#include "App_flight.h"
Gyro_Acc_Struct Gyro_Acc;//六轴数据结构体实例化


void App_Flight_Get_Euler_Angle(void)
{
    //1.获取mpu6050测量的数据
    Int_Mpu6050_Get_Data(&Gyro_Acc);

    //打印陀螺仪速度
    //Debug_Printf(":%d,%d,%d\n",Gyro_Acc.Gy.Gy_X,Gyro_Acc.Gy.Gy_Y,Gyro_Acc.Gy.Gy_Z);

    //打印加速度
    Debug_Printf(":%d,%d,%d\n",Gyro_Acc.Acc.Acc_X,Gyro_Acc.Acc.Acc_Y,Gyro_Acc.Acc.Acc_Z);

}

