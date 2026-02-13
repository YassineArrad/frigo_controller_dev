/*
 * fsm.h
 *
 *  Created on: Feb 10, 2026
 *      Author: Yassin
 */

#ifndef INC_FSM_H_
#define INC_FSM_H_

#include <stdint.h>

#ifndef MAX_STATES
	#define MAX_STATES 5
#endif

typedef struct
{
    uint8_t id;
    void (*run)(void *ctx);
    void (*leave)();
} State;

typedef struct
{
    void *ctx;
    State *states[MAX_STATES];
    State *currentState;
} Machine;

void switchState(Machine *machine, uint8_t id);
uint8_t stateMachineProcess(Machine *machine, void *ctx);


#endif /* INC_FSM_H_ */
