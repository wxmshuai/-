/*
 * task_host.c  host任务
 *
 * 职责：
 * (1)指示灯板作业：led_board_opt->work() 驱动网络灯/保险丝灯的闪烁节奏
 * (2)调试命令行作业：cmd_line_work() 从uart0解析cmdline命令
 *    (如 ota/ctrl/reboot等调试命令，见work_debug.c)
 * 注：host即"宿主/人机交互"任务，处理本地调试与状态指示，优先级较低(2)
 */
#include "framework.h"

#include "cmdline.h"
#include "led_board.h"

extern void myprintf(char* format, ...);
void task_host_entry(void *arg)
{
    myprintf("%s\r\n",__func__);
    while(1)
    {
        //指示灯作业(200ms为一次灯效节拍) 并且借助系统时钟使用的是非阻塞式延时
        led_board_opt->work(200);
        //调试命令行解析(非阻塞，有完整命令才执行)
        cmd_line_work();
        vTaskDelay( pdMS_TO_TICKS( 5 ) );
    }
}

static TaskHandle_t TaskHandle_host;

void create_task_of_host(void)
{
	myprintf("%s\r\n",__FUNCTION__);
	//创建任务
	xTaskCreate( task_host_entry, (const char *)"host", 1024, NULL, 2, &TaskHandle_host );

}

