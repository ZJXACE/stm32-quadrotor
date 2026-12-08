#include "App_flight.h"
#include "Com_imu.h"

Gyro_Acc_Struct Gyro_Acc; // 六轴数据结构体实例化
Gyro_Acc_Struct last_gyro;

Euler_Struct euler_angle; // 四元数解算出来的欧拉角（单位：度）

void App_Flight_Get_Euler_Angle(void)
{
    // 1.获取mpu6050测量的数据
    Int_Mpu6050_Get_Data(&Gyro_Acc);

    // 2.对三轴角速度进行低通滤波
    //   output = 加权系数*last_output + (1-加权系数)*本次测量值
    Gyro_Acc.Gy.Gy_X = Common_Filter_LowPass(Gyro_Acc.Gy.Gy_X, last_gyro.Gy.Gy_X);
    Gyro_Acc.Gy.Gy_Y = Common_Filter_LowPass(Gyro_Acc.Gy.Gy_Y, last_gyro.Gy.Gy_Y);
    Gyro_Acc.Gy.Gy_Z = Common_Filter_LowPass(Gyro_Acc.Gy.Gy_Z, last_gyro.Gy.Gy_Z);

    // 更新上一次的值
    last_gyro.Gy.Gy_X = Gyro_Acc.Gy.Gy_X;
    last_gyro.Gy.Gy_Y = Gyro_Acc.Gy.Gy_Y;
    last_gyro.Gy.Gy_Z = Gyro_Acc.Gy.Gy_Z;

    // 3.对加速度进行卡尔曼滤波
    Gyro_Acc.Acc.Acc_X = Common_Filter_KalmanFilter(&kfs[0], Gyro_Acc.Acc.Acc_X);
    Gyro_Acc.Acc.Acc_Y = Common_Filter_KalmanFilter(&kfs[1], Gyro_Acc.Acc.Acc_Y);
    Gyro_Acc.Acc.Acc_Z = Common_Filter_KalmanFilter(&kfs[2], Gyro_Acc.Acc.Acc_Z);

    // 4.四元数姿态解算：角速度积分 + 加速度纠偏
    //   dt = 0.006 秒，对应 APP_freertos_task.c 里的 MOTOR_task_period(6ms)
    //   想让姿态跟得更快，就把加速度的卡尔曼那三行注释掉，直接用原始值喂进去
    Common_IMU_GetEulerAngle(&Gyro_Acc, &euler_angle, 0.006f);

    // 5.打印看角度（单位：度，这里乘 100 当整数打，避免 %f 在 MicroLIB 下打不出来）
    //Debug_Printf("%d,%d,%d\n",
    //             (int)(euler_angle.roll * 100),
    //             (int)(euler_angle.pitch * 100),
    //             (int)(euler_angle.yaw * 100));

    // 打印陀螺仪原始值
    //Debug_Printf(":%d,%d,%d\n",Gyro_Acc.Gy.Gy_X,Gyro_Acc.Gy.Gy_Y,Gyro_Acc.Gy.Gy_Z);

    // 打印加速度原始值
    //Debug_Printf(":%d,%d,%d\n",Gyro_Acc.Acc.Acc_X,Gyro_Acc.Acc.Acc_Y,Gyro_Acc.Acc.Acc_Z);
}
