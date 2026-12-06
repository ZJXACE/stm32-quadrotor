#include "Int_Mpu6050.h"

//想有I2c通信,得现有I2c读写字节,1.写
void Int_Mpu6050_Write_reg(uint8_t reg, uint8_t data)
{
    HAL_I2C_Mem_Write(&hi2c1, MPU6050_ADDR_WRITE,reg,I2C_MEMADD_SIZE_8BIT,&data,1,1000);
}

void Int_Mpu6050_Read_reg(uint8_t reg, uint8_t *data)
{
    HAL_I2C_Mem_Read(&hi2c1,MPU6050_ADDR_READ,reg,I2C_MEMADD_SIZE_8BIT,data,1,1000);

}
//MPU6050初始化函数
void Int_Mpu6050_Init(void)
{
    //复位MPU6050
    //1.往Pow_mgmt_1寄存器,也就是0x6B,写入0x80
    Int_Mpu6050_Write_reg(0x6B,0x80);
    //2.等待读取到0x40,默认恢复完成,但还是记得需要再设置为0x00,进入正常工作状态
    uint8_t data;
    Int_Mpu6050_Read_reg(0x6B,&data);
    while(data!=0x40)
    {
        Int_Mpu6050_Read_reg(0x6B,&data);
    }
    //这时候确定,进入默认转台,随后写入0x01进入正常工作状态,且pll时钟源为内部时钟
    Int_Mpu6050_Write_reg(0x6B,0x01);

    //配置角速度传感器,量程+_2000 dps
    Int_Mpu6050_Write_reg(0x1B,0x18);

    //配置加速度传感器,量程+_2g g
    Int_Mpu6050_Write_reg(0x1C,0x00);


    //关闭中断使能寄存器,因为用不到中断
    //Int_Mpu6050_Write_reg(0x38,0x00);

    //关闭用户配置寄存器,不使用FIFO,不适用拓展I2c
    //Int_Mpu6050_Write_reg(0x6A,0x00);

    //设置陀螺仪采样频率,陀螺仪监控三轴加速度和三轴角速度,默认是1000HZ,
    //基本逻辑,:不能改太低,
    Int_Mpu6050_Write_reg(0x19,0x01);//二分频,这样就是500hz

    //低通滤波,设置加速度滤波184hz 角速度滤波188 ,就是填1
    Int_Mpu6050_Write_reg(0x1A,0x01);

    //配置使用的系统时钟添加PLL
    //Int_Mpu6050_Write_reg(0x6B,0x01);
}

//读取三轴陀螺仪数据的函数
void Int_Mpu6050_Get_Gyro(Gy_Struct *Gy)
{
    //从0x43寄存器开始读取,共6个字节,每个字节2个字节
    uint8_t hight = 0;
    uint8_t low = 0;
    //X轴
    Int_Mpu6050_Read_reg(MPU_GYRO_XOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_GYRO_XOUTL_REG,&low);
    Gy->Gy_X = (hight<<8|low);
    //Y轴
    Int_Mpu6050_Read_reg(MPU_GYRO_YOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_GYRO_YOUTL_REG,&low);
    Gy->Gy_Y = (hight<<8|low);

    //Z轴
    Int_Mpu6050_Read_reg(MPU_GYRO_ZOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_GYRO_ZOUTL_REG,&low);
    Gy->Gy_Z = (hight<<8|low);

}

//读取三轴加速度数据的函数
void Int_Mpu6050_Get_Acc(Acc_Struct *Acc)
{
    uint8_t hight = 0;
    uint8_t low = 0;
    //X轴
    Int_Mpu6050_Read_reg(MPU_ACCEL_XOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_ACCEL_XOUTL_REG,&low);
    Acc->Acc_X = (hight<<8|low);
    //Y轴
    Int_Mpu6050_Read_reg(MPU_ACCEL_YOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_ACCEL_YOUTL_REG,&low);
    Acc->Acc_Y = (hight<<8|low);
    //Z轴
    Int_Mpu6050_Read_reg(MPU_ACCEL_ZOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_ACCEL_ZOUTL_REG,&low);
    Acc->Acc_Z = (hight<<8|low);
}

//一次读取三轴陀螺仪数据和三轴加速度数据的函数
void Int_Mpu6050_Get_Data(Gyro_Acc_Struct *Gyro_Acc)
{
    Int_Mpu6050_Get_Gyro(&Gyro_Acc->Gy);
    Int_Mpu6050_Get_Acc(&Gyro_Acc->Acc);
}

