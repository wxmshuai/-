/*
 * task_ctrl.c  ctrl任务(控制任务)
 *
 * 职责：运行业务主循环 work_cycle_entry()，包含三件事(见work.c)：
 * (1)work_sock_ctrl()    管理插座作业(充电中订单的开关/超时结束控制)
 * (2)work_deal_order()   从消息队列mq_ntc取出网络下发的订单并处理(开/关插座)
 * (3)work_cycle_reboot() 周期性重启(避免FreeRTOS 32位系统滴答49天溢出问题)
 * 注：所有与"插座业务"相关的逻辑都收敛在本任务，与其他任务通过消息队列交互
 */
#include "framework.h"

#include "hlw8012.h"
#include "work.h"

void task_ctrl_entry(void *arg)
{
    //myprintf("%s\r\n",__func__);
	
	
	while(1)
	{
		//业务主循环：插座管理 + 订单处理 + 周期重启
		work_cycle_entry();
		
		vTaskDelay( pdMS_TO_TICKS( 5 ) );
	}
	
}

static TaskHandle_t TaskHandle_ctrl;

void create_task_of_ctrl(void)
{
	myprintf("%s\r\n",__FUNCTION__);
	//创建任务
	xTaskCreate( task_ctrl_entry, (const char *)"ctrl", 1024, NULL, 2, &TaskHandle_ctrl );

}

