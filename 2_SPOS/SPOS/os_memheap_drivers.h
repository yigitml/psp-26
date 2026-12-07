/*
 * os_memheap_drivers.h
 *
 * Created: 4.12.2026 16:13:51
 *  Author: QP
 */ 


#ifndef OS_MEMHEAP_DRIVERS_H_
#define OS_MEMHEAP_DRIVERS_H_

#include "os_core.h"
#include "defines.h"
#include "lcd.h"
#include "os_input.h"
#include "util.h"

#include "os_mem_drivers.h"

#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <stdio.h>

typedef enum {
	OS_MEM_FIRST, 
	OS_MEM_NEXT, 
	OS_MEM_BEST,
	OS_MEM_WORST
	
	} AllocStrategy;

typedef struct Heap {
	MemDriver *driver;
	MemAddr mapStart;
	MemAddr useStart;
	size_t mapSize;
	size_t useSize;
	AllocStrategy strategy;
	char *name;
	} Heap;


extern Heap intHeap__;

#define intHeap (&intHeap__)

#endif /* OS_MEMHEAP_DRIVERS_H_ */