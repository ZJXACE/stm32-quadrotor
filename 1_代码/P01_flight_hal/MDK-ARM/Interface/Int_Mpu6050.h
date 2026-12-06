#ifndef __INT_MPU6050_H__
#define __INT_MPU6050_H_

#include "main.h"
#include "i2c.h"
#include "Com_config.h"
#include "stdlib.h"
#include "FreeRTOS.h"
#include "task.h"

//1.定义从设备地址
#define MPU6050_ADDR 0x68

//宏定义
#define MPU_SELF_TESTX_REG 0X0D // 自检寄存器 X
#define MPU_SELF_TESTY_REG 0X0E // 自检寄存器 Y
#define MPU_SELF_TESTZ_REG 0X0F // 自检寄存器 Z
#define MPU_SELF_TESTA_REG 0X10 // 自检寄存器 A
#define MPU_SAMPLE_RATE_REG 0X19 // 采样频率分频器
#define MPU_CFG_REG 0X1A // 配置寄存器
#define MPU_GYRO_CFG_REG 0X1B // 陀螺仪配置寄存器
#define MPU_ACCEL_CFG_REG 0X1C // 加速度计配置寄存器
#define MPU_MOTION_DET_REG 0X1F // 运动检测阀值设置寄存器
#define MPU_FIFO_EN_REG 0X23 // FIFO 使能寄存器
#define MPU_I2CMST_CTRL_REG 0X24 // IIC 主机控制寄存器
#define MPU_I2CSLV0_ADDR_REG 0X25 // IIC 从机 0 器件地址寄存器
#define MPU_I2CSLV0_REG 0X26 // IIC 从机 0 数据地址寄存器
#define MPU_I2CSLV0_CTRL_REG 0X27 // IIC 从机 0 控制寄存器
#define MPU_I2CSLV1_ADDR_REG 0X28 // IIC 从机 1 器件地址寄存器
#define MPU_I2CSLV1_REG 0X29 // IIC 从机 1 数据地址寄存器
#define MPU_I2CSLV1_CTRL_REG 0X2A // IIC 从机 1 控制寄存器

#define MPU_I2CSLV2_ADDR_REG 0X2B // IIC 从机 2 器件地址寄存器
#define MPU_I2CSLV2_REG 0X2C // IIC 从机 2 数据地址寄存器
#define MPU_I2CSLV2_CTRL_REG 0X2D // IIC 从机 2 控制寄存器
#define MPU_I2CSLV3_ADDR_REG 0X2E // IIC 从机 3 器件地址寄存器
#define MPU_I2CSLV3_REG 0X2F // IIC 从机 3 数据地址寄存器
#define MPU_I2CSLV3_CTRL_REG 0X30 // IIC 从机 3 控制寄存器
#define MPU_I2CSLV4_ADDR_REG 0X31 // IIC 从机 4 器件地址寄存器
#define MPU_I2CSLV4_REG 0X32 // IIC 从机 4 数据地址寄存器
#define MPU_I2CSLV4_DO_REG 0X33 // IIC 从机 4 写数据寄存器
#define MPU_I2CSLV4_CTRL_REG 0X34 // IIC 从机 4 控制寄存器
#define MPU_I2CSLV4_DI_REG 0X35 // IIC 从机 4 读数据寄存器
#define MPU_I2CMST_STA_REG 0X36 // IIC 主机状态寄存器
#define MPU_INTBP_CFG_REG 0X37 // 中断/旁路设置寄存器
#define MPU_INT_EN_REG 0X38 // 中断使能寄存器
#define MPU_INT_STA_REG 0X3A // 中断状态寄存器
#define MPU_ACCEL_XOUTH_REG 0X3B // 加速度值,X 轴高 8 位寄存器
#define MPU_ACCEL_XOUTL_REG 0X3C // 加速度值,X 轴低 8 位寄存器
#define MPU_ACCEL_YOUTH_REG 0X3D // 加速度值,Y 轴高 8 位寄存器
#define MPU_ACCEL_YOUTL_REG 0X3E // 加速度值,Y 轴低 8 位寄存器
#define MPU_ACCEL_ZOUTH_REG 0X3F // 加速度值,Z 轴高 8 位寄存器
#define MPU_ACCEL_ZOUTL_REG 0X40 // 加速度值,Z 轴低 8 位寄存器
#define MPU_TEMP_OUTH_REG 0X41 // 温度值高八位寄存器
#define MPU_TEMP_OUTL_REG 0X42 // 温度值低 8 位寄存器
#define MPU_GYRO_XOUTH_REG 0X43 // 陀螺仪值,X 轴高 8 位寄存器
#define MPU_GYRO_XOUTL_REG 0X44 // 陀螺仪值,X 轴低 8 位寄存器
#define MPU_GYRO_YOUTH_REG 0X45 // 陀螺仪值,Y 轴高 8 位寄存器
#define MPU_GYRO_YOUTL_REG 0X46 // 陀螺仪值,Y 轴低 8 位寄存器
#define MPU_GYRO_ZOUTH_REG 0X47 // 陀螺仪值,Z 轴高 8 位寄存器
#define MPU_GYRO_ZOUTL_REG 0X48 // 陀螺仪值,Z 轴低 8 位寄存器
#define MPU_I2CSLV0_DO_REG 0X63 // IIC 从机 0 数据寄存器
#define MPU_I2CSLV1_DO_REG 0X64 // IIC 从机 1 数据寄存器
#define MPU_I2CSLV2_DO_REG 0X65 // IIC 从机 2 数据寄存器
#define MPU_I2CSLV3_DO_REG 0X66 // IIC 从机 3 数据寄存器
#define MPU_I2CMST_DELAY_REG 0X67 // IIC 主机延时管理寄存器
#define MPU_SIGPATH_RST_REG 0X68 // 信号通道复位寄存器
#define MPU_MDETECT_CTRL_REG 0X69 // 运动检测控制寄存器
#define MPU_USER_CTRL_REG 0X6A // 用户控制寄存器
#define MPU_PWR_MGMT1_REG 0X6B // 电源管理寄存器 1
#define MPU_PWR_MGMT2_REG 0X6C // 电源管理寄存器 2
#define MPU_FIFO_CNTH_REG 0X72 // FIFO 计数寄存器高八位
#define MPU_FIFO_CNTL_REG 0X73 // FIFO 计数寄存器低八位
#define MPU_FIFO_RW_REG 0X74 // FIFO 读写寄存器
#define MPU_DEVICE_ID_REG 0X75 // 器件 ID 寄存器

//2.定义读写地址
//2.1写地址,从设备地址右边多加一位零
#define MPU6050_ADDR_WRITE 0xD0
//2.2读地址,从设备地址右边多加一位1
#define MPU6050_ADDR_READ 0xD1
//初始化mpu6050函数
void Int_Mpu6050_Init(void);
void Int_Mpu6050_Write_reg(uint8_t reg, uint8_t data);
void Int_Mpu6050_Read_reg(uint8_t reg, uint8_t *data);

//读取三轴陀螺仪数据的函数  //
void Int_Mpu6050_Get_Gyro(Gy_Struct *Gy);

//读取三轴加速度数据的函数//抖动严重
void Int_Mpu6050_Get_Acc(Acc_Struct *Acc);

//一次读取三轴陀螺仪数据和三轴加速度数据的函数
void Int_Mpu6050_Get_Data(Gyro_Acc_Struct *Gyro_Acc);

//进行零偏校准数据函数
void Int_Mpu6050_calibrate_Data(void);
#endif

