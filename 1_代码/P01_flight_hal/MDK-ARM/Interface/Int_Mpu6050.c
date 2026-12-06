#include "Int_Mpu6050.h"

int32_t Accx_sum_offset = 0;
int32_t Accy_sum_offset = 0;
int32_t Accz_sum_offset = 0;
int32_t Gyrox_sum_offset = 0;
int32_t Gyroy_sum_offset = 0;
int32_t Gyroz_sum_offset = 0;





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

    //设置陀螺仪采样频率,陀螺仪监控三轴加速度和三轴角速度,默认是1000HZ,
    //基本逻辑,:不能改太低,
    Int_Mpu6050_Write_reg(0x19,0x01);//二分频,这样就是500hz

    //低通滤波,设置加速度滤波184hz 角速度滤波188 ,就是填1
    Int_Mpu6050_Write_reg(0x1A,0x01);

    //校准数据传感器
    Int_Mpu6050_calibrate_Data();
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
    Gy->Gy_X = (hight<<8|low)-Gyrox_sum_offset;
    //Y轴
    Int_Mpu6050_Read_reg(MPU_GYRO_YOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_GYRO_YOUTL_REG,&low);
    Gy->Gy_Y = (hight<<8|low)-Gyroy_sum_offset;

    //Z轴
    Int_Mpu6050_Read_reg(MPU_GYRO_ZOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_GYRO_ZOUTL_REG,&low);
    Gy->Gy_Z = (hight<<8|low)-Gyroz_sum_offset;

}

//读取三轴加速度数据的函数
void Int_Mpu6050_Get_Acc(Acc_Struct *Acc)
{
    uint8_t hight = 0;
    uint8_t low = 0;
    //X轴
    Int_Mpu6050_Read_reg(MPU_ACCEL_XOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_ACCEL_XOUTL_REG,&low);
    Acc->Acc_X = (hight<<8|low)-Accx_sum_offset;
    //Y轴
    Int_Mpu6050_Read_reg(MPU_ACCEL_YOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_ACCEL_YOUTL_REG,&low);
    Acc->Acc_Y = (hight<<8|low)-Accy_sum_offset;
    //Z轴
    Int_Mpu6050_Read_reg(MPU_ACCEL_ZOUTH_REG,&hight);
    Int_Mpu6050_Read_reg(MPU_ACCEL_ZOUTL_REG,&low);
    Acc->Acc_Z = (hight<<8|low)-Accz_sum_offset;
}

//一次读取三轴陀螺仪数据和三轴加速度数据的函数
void Int_Mpu6050_Get_Data(Gyro_Acc_Struct *Gyro_Acc)
{
    Int_Mpu6050_Get_Gyro(&Gyro_Acc->Gy);
    Int_Mpu6050_Get_Acc(&Gyro_Acc->Acc);
}

//进行零偏校准数据函数
void Int_Mpu6050_calibrate_Data(void)//mpu6050初始化函数调用
{
    //1.判断什么时候开始校准,确保当飞机静止时,进行校准,飞机静止时,变化范围定一个,比如定400,这时候一般就保证飞机的变化量虽然有但合理,是静止的,而不是有别的外力移动导致的干扰(因为保证起始状态)
    //数据差等于当前数据减上一次数据
    Gyro_Acc_Struct gyro_acc_last_data = {0};
    Gyro_Acc_Struct gyro_acc_current_data = {0};

    Int_Mpu6050_Get_Data(&gyro_acc_last_data);//为什么先定为下一个数据呢?因为先默认一个数据,再在while循环中再获取最新的,然后在循环中,最新的数据再赋值给last,循环
    uint16_t count = 0;

    //2.进入判断
    while(count<100)//当连续采集100次,都符合要求,则说明可以开始校准,看似很久实则还好,毕竟采集一次时间很短
    {
        Int_Mpu6050_Get_Data(&gyro_acc_current_data);
        if(abs(gyro_acc_current_data.Acc.Acc_X-gyro_acc_last_data.Acc.Acc_X)<=400&&abs(gyro_acc_current_data.Acc.Acc_Y-gyro_acc_last_data.Acc.Acc_Y)<=400&&abs(gyro_acc_current_data.Acc.Acc_Z-gyro_acc_last_data.Acc.Acc_Z)<=400)//差值的绝对值小于等于400,则说明变化量合理,是静止的
        {
            count++;//满足一次采集就加1
        }
        else
        {
            count = 0;//不满足一次采集,则重置计数器
        }
        gyro_acc_last_data = gyro_acc_current_data;

        vTaskDelay(6);
    }

    //3.到达这里即可开始校准编写
    //先清零偏移值
    int32_t Accx_sum = 0;
    int32_t Accy_sum = 0;
    int32_t Accz_sum = 0; 

    int32_t Grox_sum = 0;
    int32_t Groy_sum = 0;
    int32_t Groz_sum = 0;


    
    //连续读取一百次,并累加偏移值
    for (uint8_t i = 0; i < 100; i++)
    {
        Int_Mpu6050_Get_Data(&gyro_acc_current_data);
        Accx_sum += (gyro_acc_current_data.Acc.Acc_X)-0;
        Accy_sum += (gyro_acc_current_data.Acc.Acc_Y)-0;
        Accz_sum += (gyro_acc_current_data.Acc.Acc_Z)-(32768/2);//平方时,z轴默认1g

        Grox_sum += (gyro_acc_current_data.Gy.Gy_X)-0;
        Groy_sum += (gyro_acc_current_data.Gy.Gy_Y)-0;
        Groz_sum += (gyro_acc_current_data.Gy.Gy_Z)-0;

        vTaskDelay(6);//一般跟硬件传感数据有关的,都加个延迟,避免数据采集过快,导致数据不准确,一般延迟大于等于传感器的采样周期
    }
    //4.计算平均偏移值
    Accx_sum_offset = Accx_sum/100;
    Accy_sum_offset = Accy_sum/100;
    Accz_sum_offset = Accz_sum/100;

    Gyrox_sum_offset = Grox_sum/100;
    Gyroy_sum_offset = Groy_sum/100;
    Gyroz_sum_offset = Groz_sum/100;

    //这个作为校准值,在mpu6050_get_acc中,减去校准值,就是校准后的加速度值    
}

