/*
 * os_mem_drivers.h
 *
 * Created: 3.12.2026 19:01:40
 *  Author: QP
 */ 


#ifndef OS_MEM_DRIVERS_H_
#define OS_MEM_DRIVERS_H_

#include "os_core.h"
#include "defines.h"
#include "lcd.h"
#include "os_input.h"
#include "util.h"

#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <stdio.h>

// Adress of the memory
typedef uint16_t MemAddr;

// Value in memory
typedef uint8_t MemValue;

typedef void memDriverInit(void);
typedef MemValue memDriverRead(MemAddr addr);
typedef void memDriverWrite(MemAddr addr, MemValue value);


typedef struct MemDriver
	{
	memDriverInit *const init;
	memDriverRead *const read;
	memDriverWrite *const write;
	} MemDriver;


extern MemDriver intSRAM__;

#define intSRAM (&intSRAM__)

#endif /* OS_MEM_DRIVERS_H_ */