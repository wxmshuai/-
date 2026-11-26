#include "framework.h"

#include "work.h"

void task_ctrl_entry(void *arg)
{
    //myprintf("%s\r\n",__func__);
	
	
	while(1)
	{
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

