#include "solver.h"
#include <stdexcept>
#include <vector>
DPLLSolver::DPLLSolver(const FormulaInfo &f,
                       std::unique_ptr<Heuristic> heuristic)
    : num_vars_(f.num_vars), heuristic_(std::move(heuristic))
{
    heuristic_->init(f); // já fornecido: a heurística recebe a fórmula original
    assignment_.resize(num_vars_ + 1);
    watches_.resize(2 * (num_vars_ + 1));

    WatchedClause auxAssistidora;
    int contatorClausula = 0;
    for (Clause auxClause : f.clauses)
    {

        auxAssistidora.watch1 = auxClause[0];
        if (auxClause.size() > 1)
        {
            auxAssistidora.watch2 = auxClause[1];
        }
        else
        {
            auxAssistidora.watch2 = auxClause[0];
        }
        auxAssistidora.literals = auxClause;
        ClausulasAssistidoras.emplace_back(auxAssistidora);
        watches_[auxAssistidora.watch1].emplace_back(contatorClausula);
        watches_[auxAssistidora.watch2].emplace_back(contatorClausula);
        contatorClausula++;
    }
    // TODO: inicializar assignment_ e decision_level_ com tamanho num_vars_ + 1
    //       (variáveis indexadas de 1; a posição 0 não é usada)
    //       e watches_ com tamanho 2 * (num_vars_ + 1) (um slot por literal)
    // Para cada cláusula em f.clauses, criar um WatchedClause
    // com watch1=0 e watch2=1 (ou cláusula unitária: watch1=watch2=0)
    // e registrar nas listas watches_
}

Result DPLLSolver::solve()
{
    // TODO (antes do laço): propagar as cláusulas unitárias da entrada
    //   (watch1 == watch2 == 0) no nível 0 — o bcp() só é disparado por
    //   literais falsificados, então elas não seriam vistas sozinhas.
    //   Se duas unitárias forem contraditórias: retornar UNSAT.

    while (true)
    {
        // TODO:
        // 1. Chamar bcp(). Se retornar false (conflito):
        //    - Se estamos no nível 0: retornar UNSAT
        //    - Senão: backtrack() e continuar
        // 2. Escolher próximo literal via heuristic_->choose_literal(assignment_)
        // 3. Se -1: todas variáveis valoradas → retornar SAT
        // 4. Senão: registrar novo nível de decisão e assign(literal, nivel)
    }
}

bool DPLLSolver::bcp(const FormulaInfo &f)
{
    while (qhead_ < trail_.size())
    {
        Literal l = trail_[qhead_++];

        // l ficou TRUE, então -l ficou FALSE.
        // Precisamos olhar as cláusulas que observam -l.
        auto &listaWatches = watches_[neg(l)];

        for (size_t i = 0; i < listaWatches.size();)
        {
            int idClausula = listaWatches[i];
            WatchedClause &clause = ClausulasAssistidoras[idClausula];

            // Descobrir qual dos dois watches ficou falso
            Literal &falseWatch =
                (clause.watch1 == neg(l))
                    ? clause.watch1
                    : clause.watch2;

            Literal otherWatch =
                (clause.watch1 == neg(l))
                    ? clause.watch2
                    : clause.watch1;

            // Se o outro watch é TRUE, a cláusula já está satisfeita.
            if (assignment_[otherWatch] == VarState::TRUE)
            {
                ++i;
                continue;
            }

            // Procurar outro literal que possa substituir o watch falso.
            bool moved = false;

            for (Literal lit : clause.literals)
            {
                if (lit == otherWatch)
                    continue;

                if (assignment_[lit] == VarState::UNSET)
                {
                    // O watch deixa de observar o literal falso
                    // e passa a observar o literal livre.
                    falseWatch = lit;

                    // Remove a cláusula da lista do literal falso.
                    listaWatches[i] = listaWatches.back();
                    listaWatches.pop_back();

                    // Adiciona a cláusula na lista do novo watch.
                    watches_[lit].emplace_back(idClausula);

                    moved = true;
                    break;
                }
            }

            // Se conseguiu mover o watch, não precisamos mais
            // processar esta cláusula nesta lista.
            if (moved)
                continue;

            // Não existe outro literal livre.
            // Agora a cláusula é:
            //
            //     TRUE  -> já tratada acima
            //     UNSET -> cláusula unitária
            //     FALSE -> conflito

            if (assignment_[otherWatch] == VarState::UNSET)
            {
                // Cláusula unitária:
                // o outro watch precisa ser TRUE.
                assign(otherWatch, decision_level_[l]);
                ++i;
            }
            else
            {
                // Todos os literais são FALSE.
                // Encontramos um conflito.
                return false;
            }
        }
    }

    return true;
}

void DPLLSolver::assign(Literal l, int level)
{
    // TODO: marcar assignment_[var(l)], registrar decision_level_[var(l)] = level
    // Adicionar l ao trail_, notificar heurística

    assignment_[l] = VarState::TRUE;
    assignment_[neg(l)] = VarState::FALSE;

    decision_level_[l] = level;
    trail_.push_back(l);
}

void DPLLSolver::unassign(Literal l)
{
    // TODO: reverter assignment_[var(l)] para UNSET
    // Notificar heurística

    assignment_[l] = VarState::UNSET;
    assignment_[neg(l)] = VarState::UNSET;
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