#include "Com_imu.h"
/* ============================欧拉角计算================================== */

float RtA     = 57.2957795f;                        /* 弧度 -> 度 */
float Gyro_G  = 4000.0f / 65536;                    /* 度/s   （GYRO_CONFIG=0x18，量程 ±2000dps） */
float Gyro_Gr = 4000.0f / 65536 / 180 * 3.1415926f; /* 弧度/s */

#define squa(Sq) (((float)Sq) * ((float)Sq)) /* 计算平方 */

/* 快速计算 1/sqrt(num)，牛顿迭代一次 */
static float Q_rsqrt(float number)
{
    long i;
    float x2;
    float y;
    const float threehalfs = 1.5F;

    x2 = number * 0.5F;
    y  = number;
    i  = *(long *)&y;
    i  = 0x5f3759df - (i >> 1);
    y  = *(float *)&i;
    y  = y * (threehalfs - (x2 * y * y));
    return y;
}

static double normAccz; /* Z 轴上的加速度 */

/**
* @description: 根据 mpu 的 6 轴数据, 获取表征姿态的欧拉角
* @param {Gyro_Acc_Struct} *gyroAccel mpu 的 6 轴数据
* @param {Euler_Struct} *eulerAngle 计算后得到的欧拉角
* @param {float} dt 采样周期 (单位 s)
*/
void Common_IMU_GetEulerAngle(Gyro_Acc_Struct *gyroAccel,
                              Euler_Struct *eulerAngle,
                              float dt)
{
    struct V
    {
        float x;
        float y;
        float z;
    } Gravity, Acc, Gyro, AccGravity;

    static struct V GyroIntegError = {0};
    static float KpDef = 0.8f;
    static float KiDef = 0.0003f;
    static Quaternion_Struct NumQ = {1, 0, 0, 0};

    float q0_t, q1_t, q2_t, q3_t;
    float NormQuat;
    float HalfTime = dt * 0.5f;

    /* 1. 用当前四元数估一个重力方向（机体坐标系下） */
    Gravity.x = 2 * (NumQ.q1 * NumQ.q3 - NumQ.q0 * NumQ.q2);
    Gravity.y = 2 * (NumQ.q0 * NumQ.q1 + NumQ.q2 * NumQ.q3);
    Gravity.z = 1 - 2 * (NumQ.q1 * NumQ.q1 + NumQ.q2 * NumQ.q2);

    /* 2. 加速度归一化（归一化之后就跟 ±2g/±4g 的量程无关了） */
    NormQuat = Q_rsqrt(squa(gyroAccel->Acc.Acc_X) +
                       squa(gyroAccel->Acc.Acc_Y) +
                       squa(gyroAccel->Acc.Acc_Z));

    Acc.x = gyroAccel->Acc.Acc_X * NormQuat;
    Acc.y = gyroAccel->Acc.Acc_Y * NormQuat;
    Acc.z = gyroAccel->Acc.Acc_Z * NormQuat;

    /* 3. 叉乘：测量重力 × 估计重力 = 姿态误差 */
    AccGravity.x = (Acc.y * Gravity.z - Acc.z * Gravity.y);
    AccGravity.y = (Acc.z * Gravity.x - Acc.x * Gravity.z);
    AccGravity.z = (Acc.x * Gravity.y - Acc.y * Gravity.x);

    /* 4. PI 修正：比例项纠偏，积分项吃掉陀螺零偏 */
    GyroIntegError.x += AccGravity.x * KiDef;
    GyroIntegError.y += AccGravity.y * KiDef;
    GyroIntegError.z += AccGravity.z * KiDef;

    Gyro.x = gyroAccel->Gy.Gy_X * Gyro_Gr + KpDef * AccGravity.x + GyroIntegError.x;
    Gyro.y = gyroAccel->Gy.Gy_Y * Gyro_Gr + KpDef * AccGravity.y + GyroIntegError.y;
    Gyro.z = gyroAccel->Gy.Gy_Z * Gyro_Gr + KpDef * AccGravity.z + GyroIntegError.z;

    /* 5. 一阶龙格库塔法更新四元数 */
    q0_t = (-NumQ.q1 * Gyro.x - NumQ.q2 * Gyro.y - NumQ.q3 * Gyro.z) * HalfTime;
    q1_t = ( NumQ.q0 * Gyro.x - NumQ.q3 * Gyro.y + NumQ.q2 * Gyro.z) * HalfTime;
    q2_t = ( NumQ.q3 * Gyro.x + NumQ.q0 * Gyro.y - NumQ.q1 * Gyro.z) * HalfTime;
    q3_t = (-NumQ.q2 * Gyro.x + NumQ.q1 * Gyro.y + NumQ.q0 * Gyro.z) * HalfTime;

    NumQ.q0 += q0_t;
    NumQ.q1 += q1_t;
    NumQ.q2 += q2_t;
    NumQ.q3 += q3_t;

    /* 6. 四元数归一化，不然越算越偏 */
    NormQuat = Q_rsqrt(squa(NumQ.q0) + squa(NumQ.q1) +
                       squa(NumQ.q2) + squa(NumQ.q3));

    NumQ.q0 *= NormQuat;
    NumQ.q1 *= NormQuat;
    NumQ.q2 *= NormQuat;
    NumQ.q3 *= NormQuat;

    /* 7. 从四元数里取姿态 */
    float vecxZ = 2 * NumQ.q0 * NumQ.q2 - 2 * NumQ.q1 * NumQ.q3; /* 矩阵(3,1)项 */
    float vecyZ = 2 * NumQ.q2 * NumQ.q3 + 2 * NumQ.q0 * NumQ.q1; /* 矩阵(3,2)项 */
    float veczZ = 1 - 2 * NumQ.q1 * NumQ.q1 - 2 * NumQ.q2 * NumQ.q2; /* 矩阵(3,3)项 */

    float yaw_G = gyroAccel->Gy.Gy_Z * Gyro_G; /* 度/秒 */

    if ((yaw_G > 0.5f) || (yaw_G < -0.5f)) /* 数据太小当干扰，不是真的偏航动作 */
    {
        eulerAngle->yaw += yaw_G * dt;
    }

    eulerAngle->pitch = asinf(vecxZ) * RtA;      /* 俯仰角 */
    eulerAngle->roll  = atan2f(vecyZ, veczZ) * RtA; /* 横滚角 */

    /* 机体 Z 轴垂直方向上的加速度（已做倾斜补偿） */
    normAccz = gyroAccel->Acc.Acc_X * vecxZ +
               gyroAccel->Acc.Acc_Y * vecyZ +
               gyroAccel->Acc.Acc_Z * veczZ;
}

/**
* @description: 获取 Z 轴上的加速度 (如果已经倾斜,会考虑 z 轴上加速度的合成)
*/
float Common_IMU_GetNormAccZ(void)
{
    return normAccz;
}
