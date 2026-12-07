/*
 * os_memory.h
 *
 * Created: 5.12.2026 15:47:09
 *  Author: QP
 */ 


#ifndef OS_MEMORY_H_
#define OS_MEMORY_H_

#include "os_core.h"
#include "defines.h"
#include "os_scheduler.h"

#include "os_memheap_drivers.h"
#include "os_mem_drivers.h"
#include "os_memory_strategies.h"

#include <stdint.h>



MemAddr os_malloc(Heap *heap, uint16_t size);

void os_free(Heap *heap, MemAddr addr);

uint16_t os_getChunkSize(Heap const* heap, MemAddr addr);

size_t os_getMapSize(Heap const* heap);
size_t os_getUseSize(Heap const* heap);
MemAddr os_getMapStart(Heap const* heap);
MemAddr os_getUseStart(Heap const* heap);

AllocStrategy os_getAllocationStrategy(Heap const* heap);
void os_setAllocationStrategy(Heap *heap, AllocStrategy allocStrat);

#endif /* OS_MEMORY_H_ */