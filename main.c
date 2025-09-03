#define _SFLIB_IMPL
#include "../_sflib/_sflib.h"
#include "Prog.h"

//icon
//redo solver
//prune
//investigate layers
//investigate the mysterious segfault
//scaling score slice
//dont add inv parent move

//CHECK IF THE STATE IS IN THE FRONTIER BEFORE QUEUEING IT!
//check if frontier contains node with higher cost, if it does, replace it (how ?)
// make it bidirectional (iterative deepening for backwards dir?)
//heuristic(goal) == 0
//a* : f(x) = cost(x) + est_cost_to_goal(x) ??? edge_cost / # edges + corner_cost / # corners ?
    //but this is bad
//consistent : h(x) <= h(next(x)) + cost(next(x))


// change heuristic for npuzzle to cost + md ?
//make sure nodes in frontier are unique
// NO NEGATIVE VALUES
// n misplaced pieces as metric ???
// OPTIMISTIC HEURISTIC ?
// table for special cases ?

//lib ringbuffer

int main()
{
    Prog * prog;

    if (! (prog = Prog_new())) abort();
    
    while (true)
    {
        Prog_draw(prog);
        Prog_input(prog);

        if (! Prog_runs(prog)) break;

        Prog_update(prog);
    }

    Prog_del(prog);
    return 0;
}
