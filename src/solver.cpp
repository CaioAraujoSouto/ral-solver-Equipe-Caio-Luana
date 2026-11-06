#include "solver.h"
#include <stdexcept>

DPLLSolver::DPLLSolver(const FormulaInfo &f,
                       std::unique_ptr<Heuristic> heuristic)
    : num_vars_(f.num_vars), heuristic_(std::move(heuristic))
{
    heuristic_->init(f); // já fornecido: a heurística recebe a fórmula original

    // TODO: inicializar assignment_ e decision_level_ com tamanho num_vars_ + 1
    //       (variáveis indexadas de 1; a posição 0 não é usada)
    //       e watches_ com tamanho 2 * (num_vars_ + 1) (um slot por literal)
    // Para cada cláusula em f.clauses, criar um WatchedClause
    // com watch1=0 e watch2=1 (ou cláusula unitária: watch1=watch2=0)
    // e registrar nas listas watches_

    assignment_.resize(num_vars_ + 1, VarState::UNSET);
    decision_level_.resize(num_vars_ + 1, 0);

    watches_.resize(2 * (num_vars_ + 1));

    clauses_.reserve(f.num_clauses);

    for (int i = 0; i < f.num_clauses; i++)
    {
        const Clause &clause = f.clauses[i];

        // Cláusula vazia -> fórmula imediatamente insatisfatível.
        if (clause.empty())
        {
            clauses_.push_back({clause, 0, 0});
            continue;
        }

        WatchedClause wc;
        wc.literals = clause;

        if (clause.size() == 1)
        {
            wc.watch1 = 0;
            wc.watch2 = 0;

            watches_[clause[0]].push_back(i);
        }
        else
        {
            wc.watch1 = 0;
            wc.watch2 = 1;

            watches_[clause[0]].push_back(i);
            watches_[clause[1]].push_back(i);
        }

        clauses_.push_back(std::move(wc));
    }
}

Result DPLLSolver::solve()
{
    // TODO (antes do laço): propagar as cláusulas unitárias da entrada
    //   (watch1 == watch2 == 0) no nível 0 — o bcp() só é disparado por
    //   literais falsificados, então elas não seriam vistas sozinhas.
    //   Se duas unitárias forem contraditórias: retornar UNSAT.

    // Primeiro, trata cláusulas vazias.
    for (const WatchedClause &clause : clauses_)
    {
        if (clause.literals.empty())
        {
            return Result::UNSAT;
        }
    }

    // Propaga as cláusulas unitárias iniciais.
    for (const WatchedClause &clause : clauses_)
    {
        if (clause.literals.size() == 1)
        {
            Literal l = clause.literals[0];
            int v = var(l);

            VarState wanted = is_pos(l)
                                  ? VarState::TRUE
                                  : VarState::FALSE;

            // Duas cláusulas unitárias contraditórias.
            if (assignment_[v] != VarState::UNSET &&
                assignment_[v] != wanted)
            {
                return Result::UNSAT;
            }

            if (assignment_[v] == VarState::UNSET)
            {
                assign(l, 0);
            }
        }
    }

    if (!bcp())
    {
        return Result::UNSAT;
    }

    while (true)
    {
        // TODO:
        // 1. Chamar bcp(). Se retornar false (conflito):
        //    - Se estamos no nível 0: retornar UNSAT
        //    - Senão: backtrack() e continuar
        // 2. Escolher próximo literal via heuristic_->choose_literal(assignment_)
        // 3. Se -1: todas variáveis valoradas → retornar SAT
        // 4. Senão: registrar novo nível de decisão e assign(literal, nivel)

        if (!bcp())
        {
            if (trail_lim_.empty())
            {
                return Result::UNSAT;
            }

            backtrack();
            continue;
        }

        Literal l = heuristic_->choose_literal(assignment_);

        if (l == -1)
        {
            return Result::SAT;
        }

        // Novo nível de decisão.
        trail_lim_.push_back(static_cast<int>(trail_.size()));

        int level = static_cast<int>(trail_lim_.size());

        assign(l, level);
    }
}

bool DPLLSolver::bcp()
{
    // TODO: implementar BCP via watched literals.
    // Para cada literal falsificado recentemente no trail_:
    //   percorrer watches_[neg(l)] e para cada cláusula observada:
    //     - Se a cláusula já tem outro literal verdadeiro: ok
    //     - Se há literal livre: atualizar watch, mover para watches_ do novo literal
    //     - Se cláusula unitária: propagar (assign o literal restante)
    //     - Se conflito (todos falsos): retornar false
    // Retornar true se nenhum conflito
    return false;
}

void DPLLSolver::assign(Literal l, int level)
{
    // TODO: marcar assignment_[var(l)], registrar decision_level_[var(l)] = level
    // Adicionar l ao trail_, notificar heurística
}

void DPLLSolver::unassign(Literal l)
{
    // TODO: reverter assignment_[var(l)] para UNSET
    // Notificar heurística
}

void DPLLSolver::backtrack()
{
    // TODO: desfazer todas as valorações do último nível de decisão
    // usando trail_ e trail_lim_ (o literal de decisão é trail_[trail_lim_.back()]).
    // Em seguida, valorar a NEGAÇÃO desse literal de decisão no nível anterior
    // (como implicação, não como nova decisão). Sem essa inversão, a heurística
    // escolheria o mesmo literal de novo e o solver entraria em laço infinito.
}

const std::vector<VarState> &DPLLSolver::get_assignment() const
{
    return assignment_;
}