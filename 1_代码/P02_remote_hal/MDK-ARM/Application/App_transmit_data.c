#include "App_transmit_data.h"

extern Remote_Data remote;

//创建对应字节的缓冲区
uint8_t transdata_buff[TX_PLOAD_WIDTH] = {0};
/**
 * @brief 自动切换SI34R1的模式,将采集的遥控数据打包发送到飞机
 * 
 * @param None 
 * @retval None
 */
void App_Transmit_data(void)
{
    //每次发送前清零缓冲区
    memset(transdata_buff, 0, TX_PLOAD_WIDTH);
    uint32_t check_sum=0;

    //1.进入发送模式
    Int_SI24R1_TX_Mode();
    //2.发送数据=>唯一性和可靠性,(1)唯一性:帧头加上校验指定,发给对应设备检验(唯一性)
//                              (2)可靠性:发送数据的结尾 =>添加检验(可靠性) 将发送数据累加得到的值,添加到数据的末尾

//数据本身是10字节,我们自己设置帧头检验多少字节,这里我们设置3字节,校验和,设置为32字节

    //帧头字节头三位
    transdata_buff[0] = FRAME_HEAD_CHECK_1;
    transdata_buff[1] = FRAME_HEAD_CHECK_2;
    transdata_buff[2] = FRAME_HEAD_CHECK_3;

    //数据本体10字节
    transdata_buff[3]=(remote.thr>>8)&0xFF;
    transdata_buff[4]=remote.thr&0xFF;

    transdata_buff[5]=(remote.yaw>>8)&0xFF;
    transdata_buff[6]=remote.yaw&0xFF;

    transdata_buff[7]=(remote.pitch>>8)&0xFF;
    transdata_buff[8]=remote.pitch&0xFF;

    transdata_buff[9]=(remote.roll>>8)&0xFF;
    transdata_buff[10]=remote.roll&0xFF;

    //在这之前注意要开临界区,因为防止进入到44行时候,又来一个按键动了,结果回来就到清零,导致不对
    taskENTER_CRITICAL();

    transdata_buff[11]=remote.Shutdown;
    //每次发送完清零shutdown
    remote.Shutdown=0;
    transdata_buff[12]=remote.Fix_Height;
    //每次发送完清零定高
    remote.Fix_Height=0;
    
    //退出临界区
    taskEXIT_CRITICAL();
    //计算前13位的校验和
    for(uint8_t i=0;i<13;i++)
    {
        //校验和sum
        check_sum+=transdata_buff[i];
    }


    //对前13位的校验和进行存储
    transdata_buff[13]=(check_sum>>24)&0xFF;
    transdata_buff[14]=(check_sum>>16)&0xFF;
    transdata_buff[15]=(check_sum>>8)&0xFF;
    transdata_buff[16]=check_sum&0xFF;

    //发送数据包
    Int_SI24R1_TxPacket(transdata_buff);

    //检查是否发送成功,读取transdata_buff
   // Debug_Printf(":%d,%d,%d,%d\n",remote.thr,remote.yaw,remote.pitch,remote.roll);
   //打印这个数据包
   Debug_Printf("%s\n",transdata_buff);

    //10个数据的本身,因为我们里面有int16_t,是两个字节,我们定义高八位在前
    //3.恢复为接收模式
    Int_SI24R1_RX_Mode();

}
