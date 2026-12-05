#include "App_receive_data.h"

Remote_Data remote_data={0};

uint8_t recedata_buff[TX_PLOAD_WIDTH] = {0};

//声明task.c里面遥控状态
extern RemoteControl_Status remote_control_status;
/**
 * @brief 接收获取的数据包
 * 
 * @return uint8_t 0:成功,1:失败gg
 */
uint8_t App_Receive_Data(void)
{
    //数组接收前先清零
    memset(recedata_buff,0,TX_PLOAD_WIDTH);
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

    //打印数据
    Debug_Printf("%d,%d,%d,%d,%d,%d\n",remote_data.thr,remote_data.yaw,remote_data.pitch,remote_data.roll,remote_data.Shutdown,remote_data.Fix_Height);
   
    return 0;
}

//定义在这个里面尝试的次数
uint8_t try_count = 0;
//处理连接状态函数
void App_process_connection_state(uint8_t ret)
{
    if(ret==0)//接收成功
    {
        //接收数据成功一次,即为连接成功  此处全局变量只有这里会更改,在led任务里被读取,所以可以不进临界区
        remote_control_status = REMOTE_CONTROL_CONNECTED;
        //一旦传输成功,就重置尝试次数
        try_count = 0;
    }
    else if(ret==1)//:1.没接收到数据 2.接收到了错误的数据
    {
        //!!!此时不能将其判断为接收失败就说它肯定没连接上,因为遥控器是经常发,函数返回值有时候就是那一次没收到,而不是每次都没收到,所以要多给几次机会,在头文件定义了最大尝试次数为5次
        try_count++;
        //如果尝试次数超过最大尝试次数,则判断为接收失败
        if(try_count>=MAX_RECEIVE_TRY_TIMES)
        {
            remote_control_status = REMOTE_CONTROL_DISCONNECTED;
        }



    }

}
extern TaskHandle_t INT_IP5305T_hande;
//处理远程关机操作
void App_process_shutdown(void)
{
    //通知电源管理任务关机
    xTaskNotifyGive(INT_IP5305T_hande);

}
//初始状态机为Free
Thr_state thr_state = FREE;  
//进入max时间,也就是开始推高的时间
uint32_t max_enter_time = 0;

//进入min时间,也就是开始推低的时间
uint32_t min_enter_time = 0;

//空闲解锁飞行状态函数
uint8_t App_unlock(void)
{
    //为了考虑安全,解锁完成时,应该保证油门非常小,甚至为0才能解锁
    //同样进行轮询,看是否解锁成功
    switch (thr_state)
    {
    case FREE:
        
        if(remote_data.thr>=900)
        {
            //进入max模式
            thr_state = MAX;
            //记录进入max时间;操作系统中以毫秒计数的函数
            max_enter_time = xTaskGetTickCount();
        }
        break;
    case MAX:
        if(remote_data.thr<900)
        {
            //判断当前时间减去进入时间max_enter_time是否超过1000ms,超过则进入level_max模式,否则退出到free状态
            if(xTaskGetTickCount()-max_enter_time>=1000)
            {
                //进入level_max模式
                thr_state = LEVEL_MAX;
            }
            else
            {
                //回到最初free状态
                thr_state = FREE;
            }
        }   
        break;
    case LEVEL_MAX:
        //看看油门是否小于100,如果小于,则进入min模式
        if(remote_data.thr<=100)
        {
            //进入min模式
            thr_state = MIN;
            //记录进入min时间;操作系统中以毫秒计数的函数
            min_enter_time = xTaskGetTickCount();
        }

        break;
    case MIN:
        //看看持续时间是否大于1000ms,如果大于进入unlock模式
        if(xTaskGetTickCount()-min_enter_time<=1000)
        {
            //一秒内,如果油门>100,则保持失败,回到free状态
            if(remote_data.thr>100)
            {
                thr_state = FREE;
            }
        }
        else
        {
            //进入unlock模式
            thr_state = UNLOCK;
        }
        break;
    case UNLOCK:
        /* code */
        break;
    
    default:
        break;
    }
    if(thr_state==UNLOCK)
    {
        //解锁成功的话,则切换到free状态
        thr_state = FREE;
        //解锁成功的话,则返回0
        return 0;
    }
    return 1;//0 成功,1 失败
}


extern Plane_Status plane_state;
//轮询状态机函数
void App_process_state_machine(void)
{
    switch(plane_state)
    {
        case IDLE:
            if(App_unlock()==0)////////
            {
                //解锁成功的话,则切换到飞行状态
                plane_state = FLIGHT;
            }
            break;
        case FLIGHT:
            //如果遥控器未连接,则进入error状态
            if(remote_control_status==REMOTE_CONTROL_DISCONNECTED)
            {
                plane_state = Error;
            }
            else if(remote_data.Fix_Height==1)
            {   
                //固定高度,则切换到固定高度状态,退出时清零
                
                plane_state = Fix_Height;
                remote_data.Fix_Height = 0;
            }
            break;
        case Fix_Height:
            //如果遥控器未连接,则进入error状态
            if(remote_control_status==REMOTE_CONTROL_DISCONNECTED)
            {
                plane_state = Error;
            }
            //如果收到固定高度指令,则切换到飞行状态
            else if(remote_data.Fix_Height==1)
            {   
                //取消固定高度,则切换到飞行状态,退出时清零
                
                plane_state = FLIGHT;
                remote_data.Fix_Height = 0;
            }
            break;
        case Error:
            //处理失联状态,缓慢停止电机
            vTaskDelay(1000);
            plane_state = IDLE;
            break;
        default:
            break;
        
    }

}

