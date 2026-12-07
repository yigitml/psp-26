/*
 * os_memheap_drivers.c
 *
 * Created: 4.12.2026 16:14:24
 *  Author: QP
 */ 
#include "os_memheap_drivers.h"

#include "os_core.h"
#include "defines.h"
#include "lcd.h"
#include "os_input.h"
#include "util.h"
#include "os_scheduler.h"

#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <stdio.h>

Heap intHeap__ = {
	.driver = intSRAM,
	.mapStart = (AVR_SRAM_START + HEAPOFFSET),
	.useStart = (AVR_SRAM_START + HEAPOFFSET + ALLOCATION_TABLE_SIZE),
	.mapSize = ALLOCATION_TABLE_SIZE,
	.useSize = USE_TABLE_SIZE,
	.strategy = OS_MEM_FIRST,
	.name = "Internal Heap"
	};
	
void os_initHeaps(void) {
	for (uint8_t i = 0; i < os_getHeapListLength(); i++){	
		Heap *currentHeap = os_lookupHeap(i);
		MemAddr mapArrow = currentHeap->mapStart;
		for (size_t i = 0; i < currentHeap->mapSize; i++) {
			currentHeap->driver->write(mapArrow, 0x00);
			mapArrow++;	
		}
	}
}

uint8_t os_getHeapListLength(void) {return 1;}
	
Heap *os_lookupHeap(uint8_t index){
	switch (index)
	{
	case 0:
		return intHeap;
	default:
		return NULL;
	}
}