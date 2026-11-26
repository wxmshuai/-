#include "framework.h"
#include "work.h"


extern void myprintf(char* format, ...);
void task_listen_entry(void *arg)
{
    //myprintf("%s\r\n",__func__);
	
	while(1)
	{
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

