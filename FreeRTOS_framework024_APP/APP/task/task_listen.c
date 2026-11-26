/*
 * task_listen.c  listen任务(监听任务)
 *
 * 职责：
 * (1)保险丝监测：fuse->work() 周期检测保险丝状态，异常时保护动作并上报
 * (2)电能采集：hlw_opt->work() 驱动HLW8012周期采集电压/电流/功率，
 *    工作中的插座按周期通过消息队列(msg_ctn)上报电流报文给服务器
 * 注：这是安全性/实时性要求最高的作业(过流保护、电能计量)，
 *    因此本任务优先级最高(3)
 */
#include "framework.h"
#include "work.h"
#include "hlw8012.h"

extern void myprintf(char* format, ...);
void task_listen_entry(void *arg)
{
    //myprintf("%s\r\n",__func__);
	
	while(1)
	{
		//保险丝状态监测(保护动作)
		fuse->work();
		//电能芯片采集作业(电压/电流/功率采样与上报)
		hlw_opt->work();
		vTaskDelay( pdMS_TO_TICKS( 5 ) );
	}
}

static TaskHandle_t TaskHandle_listen;

void create_task_of_listen(void)
{
	myprintf("%s\r\n",__FUNCTION__);
	//创建任务
	xTaskCreate( task_listen_entry, (const char *)"listen", 1024, NULL, 3, &TaskHandle_listen );

}

