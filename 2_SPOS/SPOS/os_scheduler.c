/*! \file
 *  \brief Scheduling module for the OS.
 *
 * Contains everything needed to realise the scheduling between multiple processes.
 * Also contains functions to start the execution of programs.
 *
 *  \author Lehrstuhl Informatik 11 - RWTH Aachen
 */

#include "os_scheduler.h"

#include "lcd.h"
#include "os_core.h"
#include "os_input.h"
#include "os_scheduling_strategies.h"
#include "os_taskman.h"
#include "util.h"

#include <avr/interrupt.h>
#include <stdbool.h>

//----------------------------------------------------------------------------
// Private Types
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Globals
//----------------------------------------------------------------------------

//! Array of states for every possible process
Process os_processes[MAX_NUMBER_OF_PROCESSES];

//! Index of process that is currently executed (default: idle)
ProcessID currentProc = 0;

//----------------------------------------------------------------------------
// Private variables
//----------------------------------------------------------------------------

//! Currently active scheduling strategy
SchedulingStrategy currentStrategy = OS_SS_EVEN;

//! Count of currently nested critical sections
uint8_t criticalSectionCount = 0;

//----------------------------------------------------------------------------
// Private function declarations
//----------------------------------------------------------------------------

//! ISR for timer compare match (scheduler)
ISR(TIMER2_COMPA_vect)
__attribute__((naked));

//----------------------------------------------------------------------------
// Function definitions
//----------------------------------------------------------------------------

/*!
 *  Timer interrupt that implements our scheduler. Execution of the running
 *  process is suspended and the context saved to the stack. Then the periphery
 *  is scanned for any input events. If everything is in order, the next process
 *  for execution is derived with an exchangeable strategy. Finally the
 *  scheduler restores the next process for execution and releases control over
 *  the processor to that process.
 */
ISR(TIMER2_COMPA_vect) {
	// 2. Sichern des Laufzeitkontextes des aktuellen Prozesses auf dessen Prozessstack
	saveContext();
	// 3. Sichern des Stackpointers fur den Prozessstack des aktuellen Prozesses.
	os_processes[currentProc].sp.as_int = SP;
	//4. Setzen des SP-Registers auf den Scheduler-Stack.
	SP = BOTTOM_OF_ISR_STACK;
	
	// Uberprufung der Tasten nach Schritt 4 und vor Schritt 5
	// Taskmanager aufgerufen werden, wenn Enter + ESC gleichzeitig
	if ((os_getInput() & 0b00001001) == 0b00001001) {
		os_waitForNoInput();
		//Aufruf Funktion des Taskmanagers
		os_taskManMain();
	}
	
	// 5. Setzen des Prozesszustandes des aktuellen Prozesses auf OS_PS_READY
	if (os_processes[currentProc].state == OS_PS_RUNNING) {
		os_processes[currentProc].state = OS_PS_READY;
	}
	
	//Checksum vorher
	os_processes[currentProc].checksum = os_getStackChecksum(currentProc);
	
	
	switch (currentStrategy) {
		case OS_SS_EVEN:
			currentProc = os_Scheduler_Even(os_processes, currentProc);
			break;
		case OS_SS_INACTIVE_AGING:
			currentProc = os_Scheduler_InactiveAging(os_processes, currentProc);
			break;
		case OS_SS_RANDOM:
			currentProc = os_Scheduler_Random(os_processes, currentProc);
			break;
		case OS_SS_ROUND_ROBIN:
			currentProc = os_Scheduler_RoundRobin(os_processes, currentProc);
			break;
		case OS_SS_RUN_TO_COMPLETION:
			currentProc = os_Scheduler_RunToCompletion(os_processes, currentProc);
			break;
		default:
			break;
	}
	
	// Checksum nachher, Error falls vorher != nachher
	if (os_processes[currentProc].checksum != os_getStackChecksum(currentProc)) {
		os_error("Stack inconsistent");
	}
	
	// 7. Setzen des Prozesszustandes des fortzusetzenden Prozesses auf OS_PS_RUNNING.
	os_processes[currentProc].state = OS_PS_RUNNING;
	
	// 8. Wiederherstellen des Stackpointers 
	SP = os_processes[currentProc].sp.as_int;
	
	// 9. Wiederherstellen des Laufzeitkontextes durch Assemblermakro restoreContext()
	restoreContext();
}

/*!
 *  This is the idle program. The idle process owns all the memory
 *  and processor time no other process wants to have.
 */
void idle(void){
	while(1){
		lcd_writeChar('.');
		delayMs(DEFAULT_OUTPUT_DELAY);
	}
}

/*!
 *  This function is used to register the given program for execution.
 *  A stack will be provided if the process limit has not yet been reached.
 *  This function is multitasking safe. That means that programs can repost
 *  themselves, simulating TinyOS 2 scheduling (just kick off interrupts ;) ).
 *
 *  \param program  The function of the program to start.
 *  \param priority A priority ranging 0..255 for the new process:
 *                   - 0 means least favourable
 *                   - 255 means most favourable
 *                  Note that the priority may be ignored by certain scheduling
 *                  strategies.
 *  \return The index of the new process or INVALID_PROCESS as specified in
 *          defines.h on failure
 */
ProcessID os_exec(Program *program, Priority priority) {
	os_enterCriticalSection();
	
	// Invalid falls program = NULL
    if (program == NULL){ 
		os_leaveCriticalSection();
		return INVALID_PROCESS;
	} 
	
	//Finde nachster freier Index
    ProcessID nextEmptyIndex = 0;
    while (nextEmptyIndex < MAX_NUMBER_OF_PROCESSES && os_processes[nextEmptyIndex].state != OS_PS_UNUSED){
		nextEmptyIndex++;
	}
	
	// Invalid falls keiner freier Index
	if (nextEmptyIndex == MAX_NUMBER_OF_PROCESSES) {
		os_leaveCriticalSection();
		return INVALID_PROCESS;
	}
	
	//Setze Stackpointer als höchste Position im Stack
	os_processes[nextEmptyIndex].sp.as_int = PROCESS_STACK_BOTTOM(nextEmptyIndex);
	
	// Programmadresse als uint16t, damit es im Speicherplatz gespeichert werden kann
	uint16_t progAdress = (uint16_t) os_dispatcher;
	// Jede Speicherstelle nur 8 Bits => in zwei teilen
	uint8_t lowBits = (uint8_t) progAdress;
	uint8_t highBits = (uint8_t) (progAdress >> 8);
	
	//Setze Adresse des Programms im Speicherplatz 
	*os_processes[nextEmptyIndex].sp.as_ptr = lowBits;
	 os_processes[nextEmptyIndex].sp.as_ptr--;
	*os_processes[nextEmptyIndex].sp.as_ptr = highBits;
	os_processes[nextEmptyIndex].sp.as_ptr--;
	
	// Init 32 Prozessorregistern + SREG als 0
	for (int i = 1; i <= 33; i++) {
		*os_processes[nextEmptyIndex].sp.as_ptr = 0;
		os_processes[nextEmptyIndex].sp.as_ptr--;
	}

	// Uberprufe CheckSum nach init von sp
	os_processes[nextEmptyIndex].checksum = os_getStackChecksum(nextEmptyIndex);
	
	// Setze die Attribute
	os_processes[nextEmptyIndex].program = program;
	os_processes[nextEmptyIndex].priority = priority;
	os_processes[nextEmptyIndex].state = OS_PS_READY;
	
	// Setze SchedulingInfo zurück
	os_resetProcessSchedulingInformation(nextEmptyIndex);
	
	os_leaveCriticalSection();
	return nextEmptyIndex;
			 
}

/*!
 *  If all processes have been registered for execution, the OS calls this
 *  function to start the idle program and the concurrent execution of the
 *  applications.
 */
void os_startScheduler(void) {
	// currentProc = idle
	currentProc = 0;
	os_processes[currentProc].state = OS_PS_RUNNING;
	//3. Setzen des Stackpointers auf den Prozessstack des Leerlaufprozesses.
	SP = os_processes[currentProc].sp.as_int;
	// 4. Sprung in den Leerlaufprozess mit restoreContext() (s. 21)
	restoreContext();
	
}

/*!
 *  In order for the Scheduler to work properly, it must have the chance to
 *  initialize its internal data-structures and register.
 */
void os_initScheduler(void){
	// Setze alle Prozesse auf OS_PS_UNUSED inkl. idle
	for (ProcessID i = 0; i < MAX_NUMBER_OF_PROCESSES; i++){
		os_processes[i].state = OS_PS_UNUSED;
	}
	
	// idle nicht im autostart, allein ausfuhren
	os_exec(idle, DEFAULT_PRIORITY);
	
	// Setze pointer node als head von autostart
	// Falls node != NULL => exec program im node mit DEFAULT_PRIORITY, dann zum nachsten node
	for (struct program_linked_list_node *node = autostart_head; node != NULL; node = node->next) {
		os_exec(node->program, DEFAULT_PRIORITY);
	}
	
}

/*!
 *  A simple getter for the slot of a specific process.
 *
 *  \param pid The processID of the process to be handled
 *  \return A pointer to the memory of the process at position pid in the os_processes array.
 */
Process *os_getProcessSlot(ProcessID pid) {
    return os_processes + pid;
}

/*!
 *  A simple getter to retrieve the currently active process.
 *
 *  \return The process id of the currently active process.
 */
ProcessID os_getCurrentProc(void) {
    return currentProc;
}

/*!
 *  Sets the current scheduling strategy.
 *
 *  \param strategy The strategy that will be used after the function finishes.
 */
void os_setSchedulingStrategy(SchedulingStrategy strategy){
	os_enterCriticalSection();
	currentStrategy = strategy;
	os_resetSchedulingInformation(strategy);
	os_leaveCriticalSection();
}

/*!
 *  This is a getter for retrieving the current scheduling strategy.
 *
 *  \return The current scheduling strategy.
 */
SchedulingStrategy os_getSchedulingStrategy(void) {
    return currentStrategy;
}

/*!
 *  Enters a critical code section by disabling the scheduler if needed.
 *  This function stores the nesting depth of critical sections of the current
 *  process (e.g. if a function with a critical section is called from another
 *  critical section) to ensure correct behaviour when leaving the section.
 *  This function supports up to 255 nested critical sections.
 */
void os_enterCriticalSection(void) {
	uint8_t gieb = (SREG & 0b10000000);
	SREG &= 0b01111111;
	
	if (criticalSectionCount == 255) { os_error("Overflow Fehler!");}
	else {criticalSectionCount++;}
		
	// Um den Scheduler in der Funktion os_enterCriticalSection zu deaktivieren
	TIMSK2 &= ~(1 << (OCIE2A));
	SREG |= gieb;
	
}

/*!
 *  Leaves a critical code section by enabling the scheduler if needed.
 *  This function utilizes the nesting depth of critical sections
 *  stored by os_enterCriticalSection to check if the scheduler
 *  has to be reactivated.
 */
void os_leaveCriticalSection(void){
	uint8_t gieb = (SREG & 0b10000000);
	SREG &= 0b01111111;
	
	if (criticalSectionCount == 0) { os_error("Underflow Fehler!");}
	else {criticalSectionCount--;}
		
	if (criticalSectionCount == 0){TIMSK2 |= (1 << (OCIE2A));} 
	SREG |= gieb;
}

/*!
 *  Calculates the checksum of the stack for a certain process.
 *
 *  \param pid The ID of the process for which the stack's checksum has to be calculated.
 *  \return The checksum of the pid'th stack.
 */
StackChecksum os_getStackChecksum(ProcessID pid) {
	StackChecksum stackCheckSum = 0;
	//kleinste (nachste) freie Position
	uint8_t *localPtr = os_processes[pid].sp.as_ptr;
	
	// Inkrementierem zur ersten kleinsten belegten Position
	localPtr++;
	
	// XOR mit jeder belegten Position bis nach dem PROCESS_STACK_BOTTOM
	for (; ((uint16_t) localPtr) <= PROCESS_STACK_BOTTOM(pid); localPtr++) {
		 //check Sum mit XOR
		stackCheckSum = stackCheckSum ^ *localPtr;

	}
	// Endergebnis ist die Prüfsumme
    return stackCheckSum;
}



bool os_kill(ProcessID pid) {
	// Enter crit. Section to prevent process switch
	os_enterCriticalSection();
	
	// Check for valid PID
	if (pid == 0 || pid >= MAX_NUMBER_OF_PROCESSES) {
		os_leaveCriticalSection();
		return false;
	// Check if process is in use
	} else if (os_processes[pid].state == OS_PS_UNUSED) {
		os_leaveCriticalSection();
		return false;
		
		
	} else {
		// Terminate process == set as UNUSED
		os_processes[pid].state = OS_PS_UNUSED;
		
		// eigenen Terminierung
		if (os_getCurrentProc() == pid) {
			//Disable global interrupts to prevent issues
			SREG &= 0b01111111;
			
			// Leave all critical sections to enable process switch
			while (criticalSectionCount != 0) {os_leaveCriticalSection();}
				
			// Activate Timer -> ISR switches to next Process
			TIMER2_COMPA_vect();
			
			// Cant return because return address of os_kill is on the process stack of killed process
			// Process switch works additionally as a return, but just in case
			return true;
		
		//Terminierung eines anderen Prozesses
		} else {
			os_leaveCriticalSection();
			return true;
		}
	}
}


// Abstraction between os_exec and process
void os_dispatcher(void) {
	ProcessID activeProcessID = os_getCurrentProc();
	Program *activeProgram = os_processes[activeProcessID].program;
	activeProgram();
	
	os_kill(activeProcessID);
	
	// os_dispatcher should be never exited, but this should be guaranteed through os_kill
	// Endless loop just in case
	while (1) {}
}