/*
 * task_start.c  启动任务
 *
 * 职责：
 * (1)系统上电后的第一站：初始化所有硬件外设（调试串口/RTC/电能芯片/保险丝/继电器/指示灯）
 * (2)创建其余3个业务任务（host/listen/ctrl），并初始化两个消息队列
 * (3)任务最后进入主循环，负责整个网络的作业：
 *     network_entry() 是网络状态机的总入口（初始化4G模组 -> 连接服务器 -> 透传收发）
 * 注：网络作业放在启动任务里做，是因为4G模组AT交互是阻塞式状态机，
 *     独占一个任务循环，与其他业务任务互不干扰。
 */
#include "work.h"
#include "network.h"
#include "led_board.h"
#include "hlw8012.h"


extern void create_task_of_host(void);
extern void create_task_of_listen(void);
extern void create_task_of_ctrl(void); 

void myprintf(char* format, ...);
void cslock_init(void);




void task_start_entry(void *arg)
{
    printf("%s\r\n",__func__);
    //初始化uart0(调试串口，连接DAP-Link/CH340，用于打印日志和cmdline命令行)
	uart->close( _e_uart0 );
	uart->init( _e_uart0,115200 );
	uart->open( _e_uart0 );

    
    	//延时1s，避免后续代码发生异常后，芯片无法使用DAP-Link烧录代码
	//如果存在溢出清空，或者有异常访问，导致芯片死机，无法使用DAP-Link烧写程序。
	//需要按下主板的BOOT键+Reset键，先松开Reset键，再松开BOOT键。进入ISP模式。
	//使用官方的ISP工具，串口(CH340)清除flash，可以救机。
	vTaskDelay( pdMS_TO_TICKS( 1000 ) );
    
	//初始化 myprintf（printf的互斥锁版本，多个任务打印时保护uart0硬件资源）
	cslock_init();

	//从flash存储区加载工作参数(用户名/密码/网络模式/ota标志等)
	work_data_init();
    
	
	//初始化RTC为固定时间，真正的校时由网络时间同步完成(服务器下发time命令)
	utc_t utc={ 2025,1,1,0,0,0 };
	rtc->stop( );
	rtc->init( &utc );
	rtc->start();
	
	
	
	
	
	hlw_opt->init();//电能芯片初始化(HLW8012，采集电压/电流/功率)
	fuse->init();//保险丝初始化
	
	//初始化两路继电器输出引脚(每路对应一个充电插座)，上电默认打开
	gpio->set_mode( IO_ELC0,PIN_MODE_OUTPUT );
	gpio->set_mode( IO_ELC1,PIN_MODE_OUTPUT );
	gpio->write( IO_ELC0,PIN_LOW );
	gpio->write( IO_ELC1,PIN_LOW );
	
	
	
	//初始化指示灯板：网络灯先灭(未连上服务器)，保险丝灯常亮
	led_board_opt->init();
	led_board_opt->set_net( __OFF );
	led_board_opt->set_fuse( __ON );
	
    
   	//创建其他任务
	create_task_of_host();
	create_task_of_listen();
	create_task_of_ctrl(); 
	
	//初始化两个消息队列：ctn=控制任务->网络任务(上报电流/结束报文) ntc=网络任务->控制任务(订单下发)
	msg_ctn_opt->init();
	msg_ntc_opt->init();
	
	
	//初始化完成后，本任务退化为"网络任务"，专职跑网络状态机
while(1)
    {
        network_entry();
      //  myprintf( ".");
		vTaskDelay( pdMS_TO_TICKS( 5 ) );	//每5ms调度一次网络状态机
    }
}


static TaskHandle_t TaskHandle_satrt;

void create_task_of_start(void)//创建任务的函数
{   //null参数的作用 这个参数的核心用途是向新创建的任务函数传递初始化参数（或数据）。\
    当 FreeRTOS 成功创建新任务并调度其运行时，该参数会被完整地传递给任务入口函数，供任务内部使用。
    xTaskCreate(task_start_entry,(const char *)"satrt",1024,NULL,2,&TaskHandle_satrt);
                //调用的函数名称        任务名字       栈大小     优先级   接收返回的指针
}


/*----------------------------------------------------------------------------*/

static SemaphoreHandle_t cslock;
static int flag_init = 0;				//描述锁是否已经初始化了
//初始化锁
void cslock_init(void)
{
	if( flag_init == 1 ) return;
	cslock = xSemaphoreCreateMutex();
	if( cslock == NULL )
	{//说明不成功
		printf( "err:%s\r\n",__func__ );
		while(1);
	}
	flag_init = 1;
}

void cslock_get(void)
{
	if( flag_init == 0 ) return;
	
	//获取cslock，最多等待100个tick，超时，则返回错误；成功，返回TRUE
	int ret = xSemaphoreTake( cslock,0xFFFFFFFF );
	if( ret == pdTRUE )
	{//说明，成功获取了
	
	}
	else
	{//失败
		
	}
}

void cslock_free(void)
{
	if( flag_init == 0 ) return;
	xSemaphoreGive( cslock );
}


void myprintf( char* format, ... )
{
	if( flag_init == 0 ) return;
	
	char buf[256];		//最大可以打印的字符串长度
	
	va_list v_args;
	va_start( v_args,format );
	(void)vsnprintf( buf,sizeof(buf),format,v_args );
	
	va_end( v_args );
	
	//获取锁
	cslock_get();
	//使用互斥资源,因为printf最终调用到uart,指向同一个硬件资源，好几个任务同时使用，是不行的。
	printf("%s",buf);
	//释放锁
	cslock_free();
}

/*
AT

OK
------
AT+RESET
OK
^boot.rom.'v....'!\n
RDY

^MODE: 17,17

+E_UTRAN Service

+CGEV: ME PDN ACT 1

------
读取模块厂家信息
AT+CGMI

+CGMI: "AirM2M"

OK

------
读取模块的固件信息
AT+CGMR

+CGMR: "AirM2M_780EP_V1010_LTE_AT"

OK
------
查询物联网卡/SIM卡有没有插好
AT+CPIN?

+CPIN: READY

OK
------
查询信号质量
AT+CSQ

+CSQ: 22,0

OK
------
查询网络的注册状态
AT+CREG?

+CREG: 0,1

OK
------
查询附着GPRS网络
AT+CGATT?

+CGATT: 1

OK

------
设置透明传输
AT+CIPMODE=1


OK
------
设置模块为单链接
AT+CIPMUX=0

OK
------
自动获取APN

AT+CSTT="","",""

OK
------
激活移动场景,激活之后，可以去获取IP
AT+CIICR

OK
------
查询IP
AT+CIFSR

10.191.209.135
------
连接TCP服务器
AT+CIPSTART="TCP","www.armsoc.cn","9002"

AT+CIPSTART="TCP","www.armsoc.cn","9002"

OK

CONNECT

*/
