/* flow.c: the records of the routines that wait (flow.h). */
#include <stdlib.h>
#include <string.h>

#include "system/flow.h"
#include "system/state.h"

static FlowChain main_chain;

/* The chain that runs, and how deep in it the routine is that was entered last. */
static FlowChain *running;
STATE_LINK(running);
static u16 depth;

static FlowStep *flow_step(void)
{
    if (running == NULL || depth == 0) {
        abort();
    }
    return &running->steps[depth - 1];
}

FlowStep *flow_enter_keep(size_t keep_size, void **keep)
{
    FlowStep *step;

    if (running == NULL || depth == FLOW_DEPTH || keep_size > FLOW_KEEP) {
        abort();
    }
    step = &running->steps[depth++];
    if (depth > running->kept) {
        memset(step, 0, sizeof *step);
        running->kept = depth;
    }
    if (keep != NULL) {
        *keep = step->keep;
    }
    return step;
}

FlowStep *flow_enter(size_t keep_size)
{
    return flow_enter_keep(keep_size, NULL);
}

Flow flow_wait(void)
{
    (void)flow_step();
    return FLOW_WAITS;
}

Flow flow_wait_frames(u16 *left)
{
    if (*left == 0) {
        return FLOW_DONE;
    }
    (*left)--;
    return FLOW_WAITS;
}

Flow flow_done(void)
{
    (void)flow_step();
    depth--;
    running->kept = depth;
    return FLOW_DONE;
}

Flow flow_chain_run(FlowChain *chain, Flow (*top)(void))
{
    FlowChain *outer = running;
    u16 outer_depth = depth;
    Flow flow;

    running = chain;
    depth = 0;
    flow = top();
    running = outer;
    depth = outer_depth;
    return flow;
}

void flow_chain_restart(FlowChain *chain)
{
    chain->kept = 0;
}

void flow_run(Flow (*top)(void))
{
    (void)flow_chain_run(&main_chain, top);
}

void flow_restart(void)
{
    flow_chain_restart(&main_chain);
}
