#include "App_flight.h"
Gyro_Acc_Struct Gyro_Acc;//六轴数据结构体实例化

Gyro_Acc_Struct last_gyro;

void App_Flight_Get_Euler_Angle(void)
{
    //1.获取mpu6050测量的数据
    Int_Mpu6050_Get_Data(&Gyro_Acc);

  
    //2.对______角速度_______进行低通滤波________我们因为是无人机,很需要及时知道当前的姿态,所以需要采集后尽快使用,
    //对准确性要求没那么高,但一定要计算迅速
    //output=加权计数*last_output + (1-加权计数)*本次测量值
    Gyro_Acc.Gy.Gy_X = Common_Filter_LowPass(Gyro_Acc.Gy.Gy_X,last_gyro.Gy.Gy_X);
    Gyro_Acc.Gy.Gy_Y = Common_Filter_LowPass(Gyro_Acc.Gy.Gy_Y,last_gyro.Gy.Gy_Y);
    Gyro_Acc.Gy.Gy_Z = Common_Filter_LowPass(Gyro_Acc.Gy.Gy_Z,last_gyro.Gy.Gy_Z);

    //对上一次的值进行更新
    last_gyro.Gy.Gy_X = Gyro_Acc.Gy.Gy_X;
    last_gyro.Gy.Gy_Y = Gyro_Acc.Gy.Gy_Y;
    last_gyro.Gy.Gy_Z = Gyro_Acc.Gy.Gy_Z;

      //打印陀螺仪速度
    Debug_Printf(":%d,%d,%d\n",Gyro_Acc.Gy.Gy_X,Gyro_Acc.Gy.Gy_Y,Gyro_Acc.Gy.Gy_Z);

    //打印加速度
    //Debug_Printf(":%d,%d,%d\n",Gyro_Acc.Acc.Acc_X,Gyro_Acc.Acc.Acc_Y,Gyro_Acc.Acc.Acc_Z);

      
}


