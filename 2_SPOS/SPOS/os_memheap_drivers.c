/*
 * os_memheap_drivers.c
 *
 * Created: 4.12.2026 16:14:24
 *  Author: QP
 */ 
#include "os_memheap_drivers.h"

#include "os_core.h"
#include "defines.h"

#include "os_mem_drivers.h"
#include <stddef.h>

Heap intHeap__ = {
	.driver = intSRAM,
	.mapStart = (AVR_SRAM_START + HEAPOFFSET),
	.useStart = (AVR_SRAM_START + HEAPOFFSET + ALLOCATION_TABLE_SIZE),
	.mapSize = ALLOCATION_TABLE_SIZE,
	.useSize = USE_TABLE_SIZE,
	// Only First Fit for Versuch 3
	.strategy = OS_MEM_FIRST,
	.name = "Internal Heap"
	};

// init ALL Heaps
void os_initHeaps(void) {
	// Go through all heaps
	for (uint8_t i = 0; i < os_getHeapListLength(); i++){	
		// Select the i numbered heap
		Heap *currentHeap = os_lookupHeap(i);
		
		// Find heap's start, but dont change mapStart
		MemAddr mapArrow = currentHeap->mapStart;
		
		// Set all bytes as 0 (== 2 nibbles at the same time)
		for (size_t i = 0; i < currentHeap->mapSize; i++) {
			// Set byte as 0
			currentHeap->driver->write(mapArrow, 0x00);
			// Go to next byte
			mapArrow++;	
		}
	}
}

// Currently only intHeap, so return 1
uint8_t os_getHeapListLength(void) {return 1;}

// return heap at index, currently only intHeap
Heap *os_lookupHeap(uint8_t index){
	switch (index)
	{
	case 0:
		return intHeap;
	default:
		return NULL;
	}
}