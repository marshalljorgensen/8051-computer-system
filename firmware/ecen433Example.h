#include <8052.h>
#include <stdint.h>
#include "lcdDriver.h"

#define IO 	1
#define MEM 	0

#define KEYPAD_PORT P1


/* LCD control pin interfacing. */
#define IOM P3_4


#define SEG_7_ADDRESS 0x8000
#define ADC_ADDRESS 0xC000
#define RTC_ADDRESS 0x0000

#define START_RAM 0x0000
#define END_RAM 0xFFFF

// #define upperAddress 0x01

// RTC address registers
#ifdef upperAddress
	#define __RTC_SECONDS_REG__                 RTC_ADDRESS + (0x00 << 9) 
	#define __RTC_MINUTES_REG__                 RTC_ADDRESS + (0x01 << 9)
	#define __RTC_HOURS_REG__                	RTC_ADDRESS + (0x02 << 9)
	#define __RTC_DAYS_REG__ 		            RTC_ADDRESS + (0x03 << 9)
	#define __RTC_DATE_REG__        	        RTC_ADDRESS + (0x04 << 9)
	#define __RTC_MONTH_REG__           	    RTC_ADDRESS + (0x05 << 9)
	#define __RTC_YEAR_REG__                	RTC_ADDRESS + (0x06 << 9)
	#define __RTC_CENTURY_REG__                	RTC_ADDRESS + (0x07 << 9)
	#define __RTC_ALARM_SEC_REG__               RTC_ADDRESS + (0x08 << 9)
	#define __RTC_ALARM_MIN_REG__               RTC_ADDRESS + (0x09 << 9)
	#define __RTC_ALARM_HOUR_REG__              RTC_ADDRESS + (0x0A << 9)
	#define __RTC_ALARM_DAY_REG__               RTC_ADDRESS + (0x0B << 9)
	#define __RTC_WATCHDOG1_REG__               RTC_ADDRESS + (0x0C << 9)
	#define __RTC_WATCHDOG2_REG__               RTC_ADDRESS + (0x0D << 9)
	#define __RTC_CTRL_A_REG__                  RTC_ADDRESS + (0x0E << 9)
	#define __RTC_CTRL_B_REG__                  RTC_ADDRESS + (0x0F << 9)
	#define __RTC_RAM_ADDR_REG__				RTC_ADDRESS + (0x10 << 9)
	#define __RTC_EXT_RAM_ADDR_REG__			RTC_ADDRESS + (0x13 << 9)
#else
	#define __RTC_SECONDS_REG__                 RTC_ADDRESS + 0x00
	#define __RTC_MINUTES_REG__                 RTC_ADDRESS + 0x01
	#define __RTC_HOURS_REG__                	RTC_ADDRESS + 0x02
	#define __RTC_DAYS_REG__ 		            RTC_ADDRESS + 0x03
	#define __RTC_DATE_REG__        	        RTC_ADDRESS + 0x04
	#define __RTC_MONTH_REG__           	    RTC_ADDRESS + 0x05
	#define __RTC_YEAR_REG__                	RTC_ADDRESS + 0x06
	#define __RTC_CENTURY_REG__                	RTC_ADDRESS + 0x07
	#define __RTC_ALARM_SEC_REG__               RTC_ADDRESS + 0x08
	#define __RTC_ALARM_MIN_REG__               RTC_ADDRESS + 0x09
	#define __RTC_ALARM_HOUR_REG__              RTC_ADDRESS + 0x0A
	#define __RTC_ALARM_DAY_REG__               RTC_ADDRESS + 0x0B
	#define __RTC_WATCHDOG1_REG__               RTC_ADDRESS + 0x0C
	#define __RTC_WATCHDOG2_REG__               RTC_ADDRESS + 0x0D
	#define __RTC_CTRL_A_REG__                  RTC_ADDRESS + 0x0E
	#define __RTC_CTRL_B_REG__                  RTC_ADDRESS + 0x0F
	#define __RTC_RAM_ADDR_REG__				RTC_ADDRESS + 0x10
	#define __RTC_EXT_RAM_ADDR_REG__			RTC_ADDRESS + 0x13

#endif

// Control A Register Values
#define __CTRLA_WDF_SET__		0x02
#define __CTRLA_KSF_SET__ 		0x04
#define __CTRLA_TDF_SET__ 		0x08
#define __CTRLA_PAB_SET__		0x10
#define __CTRLA_PRS_SET__		0x20

// Control B Register Values
#define __CTRLB_WDS_SET__ 		0x01
#define __CTRLB_WDE_SET__ 		0x02
#define __CTRLB_KIE_SET__ 		0x04
#define __CTRLB_TIE_SET__ 		0x08
#define __CTRLB_TPE_SET__ 		0x10
#define __CTRLB_BME_SET__ 		0x20
#define __CTRLB_CS_SET__ 		0x40
#define __CTRLB_TE_SET__ 		0x80

//Month Control Bits
#define __MON_EOSC_SET__ 		0x80
#define __MON_E32K_SET__ 		0x40
#define __MON_BB32_SET__ 		0x20

//Masks
#define __RTC_MONTH_MASK__ 		0x1F
#define __RTC_DATE_MASK__ 		0x3F
#define __RTC_SECONDS_MASK__  	0x7F
#define __RTC_MINUTES_MASK__    0x7F
#define __RTC_HOURS_MASK__		0x3F
#define __RTC_DAYS_MASK__		0x07
#define __RTC_YEAR_MASK__		0xFF
#define __RTC_CENTURY_MASK__	0xFF

__code uint8_t rawhex[] = {0x7D, 0xEE, 0xED, 0xEB, 0xDE, 0xDD, 0xDB, 0xBE, 0xBD, 0xBB, 0xE7, 
0xD7, 0xB7, 0x77, 0x7B, 0x7E, 0x00};
__code uint8_t ascconvert[] = {0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 
0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x00};
__code uint8_t segconvert[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F,  0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71};

/* IO pointers for simplicity. This is good practice to get used to pointers!*/
volatile __xdata uint8_t* seg7_address = (uint8_t __xdata*) SEG_7_ADDRESS;
volatile __xdata uint8_t* adc_address = (uint8_t __xdata*) ADC_ADDRESS;
volatile __xdata uint8_t* read_ram_address;

/*Pointers to our variables*/
uint8_t __idata* exitFlag =  (uint8_t __idata*)(0xC0);
uint8_t __idata* button = (uint8_t __idata*)(0xC1);

//print value for the RTC
uint8_t __idata* printval = (uint8_t __idata*)(0xD0);


struct ramstruct{
	uint16_t source;
	uint16_t dest;
	uint16_t size;
	uint8_t dataT;
	uint8_t data;
};

#define ramops ((struct ramstruct __idata *)0xD9)

