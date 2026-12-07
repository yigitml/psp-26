/*
 * os_memory_strategies.h
 *
 * Created: 4.12.2026 16:15:16
 *  Author: QP
 */ 


#ifndef OS_MEMORY_STRATEGIES_H_
#define OS_MEMORY_STRATEGIES_H_


#include "os_core.h"
#include "defines.h"
#include "lcd.h"
#include "os_input.h"
#include "util.h"
#include "defines.h"

#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <stdio.h>


MemAddr os_Memory_FirstFit(Heap *heap, size_t size);

MemAddr os_Memory_NextFit(Heap *heap, size_t size);

MemAddr os_Memory_BestFit(Heap *heap, size_t size);

MemAddr os_Memory_WorstFit(Heap *heap, size_t size);

#endif /* OS_MEMORY_STRATEGIES_H_ */