/*
 * fsm.c
 *
 *  Created on: Feb 10, 2026
 *      Author: Yassin
 */

#include "fsm.h"

void switchState(Machine *machine, uint8_t id)
{
    for (uint8_t i = 0; i < MAX_STATES; i++)
    {
        if (id == machine->states[i]->id)
        {
        	machine->currentState->leave();
            machine->currentState = machine->states[i];
            return;
        }
    }
}

uint8_t stateMachineProcess(Machine *machine, void *ctx)
{
    machine->currentState->run(ctx);
    return 0;
}
