#include "App_receive_data.h"

Remote_Data remote_data={0};

uint8_t recedata_buff[TX_PLOAD_WIDTH] = {0};
/**
 * @brief 接收获取的数据包
 * 
 * @return uint8_t 0:成功,1:失败
 */
uint8_t App_Receive_Data(void)
{

   
    //数组接收前先清零
    memset(&remote_data,0,TX_PLOAD_WIDTH);
    //帧头和设置为0
     uint32_t sum = 0;
     uint32_t receve_sum = 0;

    //数组接收数据包
    Int_SI24R1_RxPacket(recedata_buff);

    //判断是否接收到数据,1.没接收到数据
    if(strlen((char *)recedata_buff)==0)
    {
        return 1;
    }
    //2.接收到数据
    //拆解帧头数据,进行判断是否是正确的帧头,如果不对,则返回1,表示失败
    if(recedata_buff[0]!=FRAME_HEAD_CHECK_1||recedata_buff[1]!=FRAME_HEAD_CHECK_2||recedata_buff[2]!=FRAME_HEAD_CHECK_3)
    {
        return 1;
    }
    //解析数据和帧尾,进行判断是否是正确的数据,如果不对,则返回1,表示失败
    for(uint8_t i = 0; i < 13; i++)
    {
       sum += recedata_buff[i];
    }
    
    receve_sum =(recedata_buff[13]<<24)|(recedata_buff[14]<<16)|(recedata_buff[15]<<8)|(recedata_buff[16]);

    if(sum!=receve_sum)
    {
        return 1;
    }

    //3.接收成功,保存数据到remote_data结构体
    remote_data.thr=recedata_buff[3]<<8|recedata_buff[4];
    remote_data.yaw=recedata_buff[5]<<8|recedata_buff[6];
    remote_data.pitch=recedata_buff[7]<<8|recedata_buff[8];
    remote_data.roll=recedata_buff[9]<<8|recedata_buff[10];

    //shutdown和fix_height数据
    remote_data.Shutdown=recedata_buff[11];
    remote_data.Fix_Height=recedata_buff[12];
   
    return 0;
}

