#include "Solver.h"
#include <string.h>

#define LIMIT       (1 << 20)
#define DEPTH_MAX   1000
#define OK          (-2)

static bool _Repr_solved(Repr const * repr)
{
    for (int k = 0; k < REPR_LEN; k ++)
    {
        if (repr->buff[k] != CUBE_CLR_STR[k]) return false;
    }

    return true;
}

static void _Repr_next(Repr * restrict dst, Repr const * src, CLR clr, int dir)
{
    memcpy(dst->buff, src->buff, REPR_LEN);
    Repr_rot(dst, clr, dir);
}

static u64 _hashf(void const * idx)
{
    return $drf(i32) idx;
}

$cmpf_gen(i32)

static i32 _idxof(Solver const * solver, Repr const * repr)
{
    return Ass_idxof(& solver, repr, Repr_hashf, Repr_cmpf);
}

static i32 _parent(Solver const * solver, i32 idx)
{
    return $drf(i32) Vec_get(& solver->parents, idx);
}

static i32 _depth(Solver const * solver, i32 idx)
{
    return $drf(i32) Vec_get(& solver->depths, idx);
}

static i32 _eval(Solver const * solver, i32 idx)
{
    return $drf(i32) Vec_get(& solver->evals, idx);
}

static bool _expanded(Solver const * solver, i32 idx)
{
    return $drf(bool) Vec_get(& solver->expanded, idx);
}

static Cmd _cmd(Solver const * solver, i32 idx)
{
    return $drf(Cmd) Vec_get(& solver->cmds, idx);
}

static bool _in_front(Solver const * solver, i32 idx)
{
    return Prq_contains(& solver->front, & idx, _hashf, i32_cmpf);
}

static i32 _hrst_compute(i32 eval, i32 depth)
{
    return eval + depth;
}

static i32 _add_with_params(Solver * solver, Repr const * repr, i32 parent, i32 depth, i32 eval, Cmd cmd)
{
    i32 idx;
    i32 hrst;

    idx = Vec_len(& solver->reprs);
    hrst = _hrst_compute(eval, depth);

    if (! Vec_push(& solver->cmds, & cmd))                  return NO_IDX;
    if (! Vec_push(& solver->depths, & depth))              return NO_IDX;
    if (! Vec_push(& solver->evals, & eval))                return NO_IDX;
    if (! Vec_push(& solver->expanded, & (bool) {false}))   return NO_IDX;
    if (! Vec_push(& solver->parents, & parent))            return NO_IDX;
    if (! Vec_push(& solver->reprs, repr))                  return NO_IDX;
    
    if (Ass_ins(& solver->idx_map, repr, & idx, _hashf, i32_cmpf) == NO_IDX) return NO_IDX;
    if (! Prq_set(& solver->front, & idx, hrst, _hashf, i32_cmpf)) return NO_IDX;

    return idx;
}

static i32 _add(Solver * solver, Repr const * repr, i32 parent, Cmd cmd, int (* f)(Repr const *))
{
    i32 eval;
    i32 depth;

    eval = f(repr);
    depth = _depth(solver, parent) + 1;

    return _add_with_params(solver, repr, parent, depth, eval, cmd);
}

static bool _init_front(Solver * solver, Repr const * repr, int (* f)(Repr const *))
{
    return _add_with_params(solver, repr, NO_IDX, 0, f(repr), (Cmd) {NO_IDX, NO_IDX});
}

static i32 _update(Solver * solver, i32 idx, i32 parent, Cmd cmd)
{
    i32 hrst;
    i32 eval;
    i32 depth;

    eval = _eval(solver, idx);
    depth = _depth(solver, parent) + 1;
    hrst = _hrst_compute(eval, depth);

    if (depth >= DEPTH_MAX) return NO_IDX;
    if (Prq_update_if_lower(& solver->front, & idx, hrst, _hashf, i32_cmpf))
    {
        Vec_set(& solver->cmds, idx, & cmd);
        Vec_set(& solver->depths, idx, & depth);
        Vec_set(& solver->parents, idx, & parent);

        return idx;
    }

    return OK;
}

static i32 _process_repr(Solver * solver, Repr const * repr, i32 parent, Cmd cmd, int (* f)(Repr const *))
{
    i32 idx;

    if ((idx = _idxof(solver, repr)) == NO_IDX)
    {
        return _add(solver, repr, parent, cmd, f);
    }
    if (_expanded(solver, idx))
    {
        return idx;
    }
    if (_update(solver, idx, parent, cmd) == NO_IDX)
    {
        return NO_IDX;
    }

    return idx;
}

static i32 _expand_top(Solver * solver, int (* f)(Repr const *))
{
    i32     idx;
    Repr *  repr;
    Repr    next;

    idx = $drf(i32) Prq_pop(& solver->front);
    repr = Vec_get(& solver->reprs, idx);

    if (_Repr_solved(repr)) return idx;

    Vec_set(& solver->expanded, idx, & (bool) {true});

    for (CLR k = 0; k < CLR_$; k ++)
    {
        for (int dir = -1; dir < 2; dir += 2)
        {
            _Repr_next(& next, repr, k, dir);
            if (_process_repr(solver, & next, idx, (Cmd) {.clr = k, .dir = dir}, f) == NO_IDX)
            {
                return NO_IDX;
            }
        }
    }

    return OK;
}

static int _backtrack(Solver const * solver, Deq * cmd_queue, i32 idx)
{
    Cmd cmd;
    int len;

    len = 0;
    while (idx)
    {
        cmd = _cmd(solver, idx);
        cmd.dir *= -1;

        if (! Deq_pushr(cmd_queue, & cmd)) return NO_IDX;

        idx = _parent(solver, idx);
        len ++;
    }

    return len;
}

static int _solve(Solver * solver, Deq * cmd_queue, int (* f)(Repr const *))
{
    i32 idx;

    while (true)
    {
        if ((idx = _expand_top(solver, f)) == NO_IDX)
        {
            return NO_IDX;
        }
        else if (idx >= 0)
        {
            return _backtrack(solver, cmd_queue, idx);
        }
    }
}

static void _reset(Solver * solver)
{
    Vec_pop_all(& solver->cmds);
    Vec_pop_all(& solver->depths);
    Vec_pop_all(& solver->evals);
    Vec_pop_all(& solver->expanded);
    Vec_pop_all(& solver->parents);
    Vec_pop_all(& solver->reprs);
    Ass_purge(& solver->idx_map);
    Prq_purge(& solver->front);
}

int Solver_solve(Solver * solver, Repr const * repr, Deq * cmd_queue, int (* f)(Repr const *))
{
    _reset(solver);
    Deq_pop_all(cmd_queue);

    if (_init_front(solver, repr, f) == NO_IDX) return NO_IDX;

    return _solve(solver, cmd_queue, f);
}

#define _DC (1 << 18)
bool Solver_new(Solver * solver)
{
    if (! Vec_new_capacity(& solver->cmds, _DC, sizeof(Cmd)))                   return false;
    if (! Vec_new_capacity(& solver->depths, _DC, sizeof(i32)))                 return false;
    if (! Vec_new_capacity(& solver->evals, _DC, sizeof(i32)))                  return false;
    if (! Vec_new_capacity(& solver->expanded, _DC, sizeof(bool)))              return false;
    if (! Vec_new_capacity(& solver->parents, _DC, sizeof(i32)))                return false;
    if (! Vec_new_capacity(& solver->reprs, _DC, sizeof(Repr)))                 return false;
    if (! Ass_new_capacity(& solver->idx_map, _DC, sizeof(Repr), sizeof(i32)))  return false;
    if (! Prq_new_capacity(& solver->front, _DC, sizeof(i32)))                  return false;

    return true;
}

void Solver_del(Solver * solver)
{
    Vec_del(& solver->cmds);
    Vec_del(& solver->depths);
    Vec_del(& solver->evals);
    Vec_del(& solver->expanded);
    Vec_del(& solver->parents);
    Vec_del(& solver->reprs);
    Ass_del(& solver->idx_map);
    Prq_del(& solver->front);

    * solver = (Solver) {};
}

