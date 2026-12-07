/*
 * os_memory_strategies.c
 *
 * Created: 4.12.2026 16:15:05
 *  Author: QP
 */ 
#include "os_memory_strategies.h"

#include "os_core.h"
#include "defines.h"
#include "lcd.h"
#include "os_input.h"
#include "util.h"
#include "os_scheduler.h"
#include "defines.h"

#include "os_memheap_drivers.h"
#include "os_mem_drivers.h"


#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <stdio.h>

MemAddr os_Memory_FirstFit(Heap *heap, size_t size) {
	if (size == 0) {return 0;}
		
	MemAddr mapArrow = heap->mapStart;
	MemAddr ChunkStartPoint = 0;
	
	size_t neededSize = size;
	for (size_t i = 0; i < heap->mapSize; i++){
		MemValue byteValue = heap->driver->read(mapArrow);
		MemValue highNibble = (byteValue >> 4);
		MemValue lowNibble = (byteValue & 0b00001111);
		
		//highNibble
		if (highNibble == 0){
			if (neededSize == size) {ChunkStartPoint = (heap->useStart + (2 * i));}
			neededSize--;
		}
		else {
			neededSize = size;
			ChunkStartPoint = 0;
		}
		if (neededSize == 0){
			return ChunkStartPoint;
		}
		
		// lowNibble
		if (lowNibble == 0){
			if (neededSize == size) {ChunkStartPoint = (heap->useStart + (2 * i) + 1);}
			neededSize--;
		}
		else {
			neededSize = size;
			ChunkStartPoint = 0;
		}
		if (neededSize == 0){
			return ChunkStartPoint;
		}
		mapArrow++;
	}
	//return 0 if not enough space found
	return 0;
}


MemAddr os_Memory_NextFit(Heap *heap, size_t size) {
	return 0;
}

MemAddr os_Memory_BestFit(Heap *heap, size_t size) {
	return 0;
}

MemAddr os_Memory_WorstFit(Heap *heap, size_t size) {
	return 0;
}


