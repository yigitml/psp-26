/*
 * os_memory.c
 *
 * Created: 5.12.2026 15:46:59
 *  Author: QP
 */ 

#include "os_memory.h"

#include "os_core.h"
#include "defines.h"
#include "os_scheduler.h"

#include "os_memheap_drivers.h"
#include "os_mem_drivers.h"
#include "os_memory_strategies.h"

#include <stdint.h>

MemAddr os_malloc(Heap *heap, uint16_t size) {
	if (heap == NULL){return 0;}
	if (size == 0 || size > os_getUseSize(heap)){return 0;}
	if (os_getCurrentProc() == 0) {return 0;}
	
	os_enterCriticalSection();
	
	MemAddr freeSpaceStart = 0;
	switch (os_getAllocationStrategy(heap)) {
		case OS_MEM_FIRST:
			freeSpaceStart = os_Memory_FirstFit(heap, size);
			break;

		case OS_MEM_NEXT:
			freeSpaceStart = os_Memory_NextFit(heap, size);
			break;

		case OS_MEM_BEST:
			freeSpaceStart = os_Memory_BestFit(heap, size);
			break;

		case OS_MEM_WORST:
			freeSpaceStart = os_Memory_WorstFit(heap, size);
			break;
		
		default:
			break;
	}
	
	if (freeSpaceStart == 0){
		os_leaveCriticalSection();
		return 0;
	} 

	MemAddr offset = (freeSpaceStart - os_getUseStart(heap));
	for (size_t i = 0; i < size; i++){
		MemAddr mapAddr = (os_getMapStart(heap) + (offset/2));
		MemValue byteValue = heap->driver->read(mapAddr);

		MemValue nibbleValue;
		//Record PID in first nibble
		if (i == 0) {
			nibbleValue = os_getCurrentProc();
		} 
		//Record F for the rest
		else {
			nibbleValue = 0xF;
		}

		//highNibble
		if ((offset%2) == 0) {
			MemValue newHighNibble = (nibbleValue << 4);
			MemValue keptLowNibble = (byteValue & 0b00001111);
			MemValue newByte = (newHighNibble | keptLowNibble);
			heap->driver->write(mapAddr, newByte);
		}
		//lowNibble
		else {
			MemValue newLowNibble = nibbleValue;
			MemValue keptHighNibble = (byteValue & 0b11110000);
			MemValue newByte = (newLowNibble | keptHighNibble);
			heap->driver->write(mapAddr, newByte);
		}
		offset++;
	}

	os_leaveCriticalSection();
	return freeSpaceStart;
}


void os_free(Heap* heap, MemAddr addr) {
	if (heap == NULL){
		os_error("Invalid heap");
		return;
	}
	
	if (addr < os_getUseStart(heap) || addr >= (os_getUseStart(heap) + os_getUseSize(heap))) {
		os_error("Invalid address");
		return;
	}

	os_enterCriticalSection();

	MemAddr offset = (addr - os_getUseStart(heap));
	MemAddr mapAddr;
	MemValue byteValue;
	MemValue nibbleValue;

	//Find beginning of chunk
	while (1) {
		mapAddr = (os_getMapStart(heap) + (offset/2));
		byteValue = heap->driver->read(mapAddr);

		//highNibble
		if ((offset%2) == 0) {
			nibbleValue = (byteValue >> 4);
		}
		//lowNibble
		else {
			nibbleValue = (byteValue & 0b00001111);
		}

		if (nibbleValue != 0xF){break;}
		if (offset == 0){
			os_leaveCriticalSection();
			return;
		}
		offset--;
	}

	//Return if nibble = empty
	if (nibbleValue == 0){
		os_error("Already free memory");
		os_leaveCriticalSection();
		return;
	}

	//Check ownership
	if (nibbleValue != os_getCurrentProc()){
		os_error("Unowned memory");
		os_leaveCriticalSection();
		return;
	}

	MemAddr chunkStart = (os_getUseStart(heap) + offset);
	uint16_t chunkSize = os_getChunkSize(heap, chunkStart);

	for (size_t i = 0; i < chunkSize; i++){
		mapAddr = (os_getMapStart(heap) + (offset/2));
		byteValue = heap->driver->read(mapAddr);

		//highNibble
		if ((offset%2) == 0) {
			MemValue keptLowNibble = (byteValue & 0b00001111);
			heap->driver->write(mapAddr, keptLowNibble);
		}
		//lowNibble
		else {
			MemValue keptHighNibble = (byteValue & 0b11110000);
			heap->driver->write(mapAddr, keptHighNibble);
		}
		offset++;
	}

	os_leaveCriticalSection();
}


uint16_t os_getChunkSize(Heap const* heap, MemAddr addr) {
	// check if heap and addr are valid
	if (heap == NULL){return 0;}
	if (addr < os_getUseStart(heap) ||
	addr >= (os_getUseStart(heap) + os_getUseSize(heap))){
		return 0;
	}

	os_enterCriticalSection();

	MemAddr offset = (addr - os_getUseStart(heap));
	MemAddr mapAddr = (os_getMapStart(heap) + (offset/2));
	MemValue byteValue = heap->driver->read(mapAddr);
	MemValue nibbleValue; 

	//highNibble
	if ((offset%2) == 0) {
		nibbleValue = (byteValue >> 4);
	}
	//lowNibble
	else {
		nibbleValue = (byteValue & 0b00001111);
	}

	//Check if memory is free
	if (nibbleValue == 0){
		os_leaveCriticalSection();
		return 0;
	}

	//Find beginning of chunk
	while (nibbleValue == 0xF) {
		if (offset == 0){
			os_leaveCriticalSection();
			return 0;
		}

		offset--;
		mapAddr = (os_getMapStart(heap) + (offset/2));
		byteValue = heap->driver->read(mapAddr);

		//highNibble
		if ((offset%2) == 0) {
			nibbleValue = (byteValue >> 4);
		}
		//lowNibble
		else {
			nibbleValue = (byteValue & 0b00001111);
		}
	}

	//Check if PID is valid
	if (nibbleValue == 0 || nibbleValue > (MAX_NUMBER_OF_PROCESSES-1)){
		os_leaveCriticalSection();
		return 0;
	}

	//Determine chunk size
	uint16_t chunkSize = 1;
	offset++;

	while (offset < os_getUseSize(heap)) {
		mapAddr = (os_getMapStart(heap) + (offset/2));
		byteValue = heap->driver->read(mapAddr);

		//highNibble
		if ((offset%2) == 0) {
			nibbleValue = (byteValue >> 4);
		}
		//lowNibble
		else {
			nibbleValue = (byteValue & 0b00001111);
		}

		if (nibbleValue != 0xF){break;}

		chunkSize++;
		offset++;
	}

	os_leaveCriticalSection();
	return chunkSize;
}


size_t os_getMapSize(Heap const* heap){
	return heap->mapSize;
}

size_t os_getUseSize(Heap const* heap){
	return heap->useSize;
}

MemAddr os_getMapStart(Heap const* heap){
	return heap->mapStart;
}

MemAddr os_getUseStart(Heap const* heap) {
	return heap->useStart;
}

AllocStrategy os_getAllocationStrategy(Heap const* heap ){
	return heap->strategy;
}

void os_setAllocationStrategy(Heap *heap, AllocStrategy allocStrat) {
	os_enterCriticalSection();
	heap->strategy = allocStrat;
	os_leaveCriticalSection();
}