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

#include "os_mem_drivers.h"
#include <stddef.h>

typedef enum {
	OS_MEM_FIRST, 
	OS_MEM_NEXT, 
	OS_MEM_BEST,
	OS_MEM_WORST
	
	} AllocStrategy;

typedef struct Heap {
	MemDriver *const driver;
	const MemAddr mapStart;
	const MemAddr useStart;
	const size_t mapSize;
	const size_t useSize;
	AllocStrategy strategy;
	const char *name;
	} Heap;

void os_initHeaps(void);

uint8_t os_getHeapListLength(void);

Heap *os_lookupHeap(uint8_t index);

// Defined in os_memheap_drivers.c 
extern Heap intHeap__;

// intHeap = address of intHeap__
#define intHeap (&intHeap__)

#endif /* OS_MEMHEAP_DRIVERS_H_ */