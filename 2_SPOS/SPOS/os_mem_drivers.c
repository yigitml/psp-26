/*
 * os_mem_drivers.c
 *
 * Created: 3.12.2026 19:01:31
 *  Author: QP
 */ 
#include "os_mem_drivers.h"

#include "os_core.h"
#include "defines.h"
#include "lcd.h"
#include "os_input.h"
#include "util.h"

#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <stdio.h>

static void initSRAM_internal(void) { }
 
static MemValue readSRAM_internal(MemAddr addr){
	return *((MemValue *)addr);
}

static void writeSRAM_internal(MemAddr addr, MemValue value){
	*((MemValue *)addr) = value;
}

MemDriver intSRAM__ = {
	.init = initSRAM_internal,
	.read = readSRAM_internal,
	.write = writeSRAM_internal
};