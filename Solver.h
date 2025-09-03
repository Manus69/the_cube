#ifndef SOLVER_H
#define SOLVER_H

#include "Repr.h"

typedef struct
{
    Vec     reprs;
    Vec     parents;
    Vec     depths;
    Vec     evals;
    Vec     cmds;
    Vec     expanded;
    Ass     idx_map;
    Prq     front;

    //
    // Vec     reprs;
    // Vec     parents;
    // Vec     cmds;
    // Vec     depth;
    // Heap    queue;
    // Htbl    tbl;
}   Solver;

int     Solver_solve(Solver * solver, Repr const * repr, Deq * cmd_queue, int (* f)(Repr const *));
bool    Solver_new(Solver * solver);
void    Solver_del(Solver * solver);

#endif