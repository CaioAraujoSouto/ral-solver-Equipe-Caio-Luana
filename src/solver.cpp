#include "solver.h"
#include <stdexcept>
#include <vector>

static VarState valor(const std::vector<VarState>& a, Literal l) {
   VarState s = a[var (l)];
   if (s== VarState::UNSET) return VarState::UNSET;
   bool verdadeiro = (s == VarState::TRUE) == is_pos(l);
   return verdadeiro ? VarState::TRUE : VarState::FALSE;
}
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

    int contatorClausula = 0;
    for (Clause auxClause : f.clauses)
    {
        WatchedClause auxAssistidora;
        auxAssistidora.literals = auxClause;
        auxAssistidora.watch1 = 0;
        auxAssistidora.watch2 = (auxClause.size() > 1) ? 1 : 0;
        if (!auxClause.empty())
        {
            watches_[auxClause[auxAssistidora.watch1]].emplace_back(contatorClausula);
            if(auxAssistidora.watch2 != auxAssistidora.watch1)
            {
                watches_[auxClause[auxAssistidora.watch2]].emplace_back(contatorClausula);
            }
        }
        
        clauses_.emplace_back(std::move(auxAssistidora));
        contatorClausula++;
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
    
    size_t qhead_ = trail_lim_.empty() ? 0 : trail_lim_.back();
    while (qhead_ < trail_.size())
    {
        Literal l = trail_[qhead_++];

        // l ficou TRUE, então -l ficou FALSE.
        // Precisamos olhar as cláusulas que observam -l.
        auto &listaWatches = watches_[neg(l)];

        for (size_t i = 0; i < listaWatches.size();)
        {
            int idClausula = listaWatches[i];
            WatchedClause &clause = clauses_[idClausula];

            // watch1/watch2 são ÍNDICES; o literal é clause.literals[índice]
            bool ehWatch1 = (clause.literals[clause.watch1] == neg(l));
            int &falseWatch = ehWatch1 ? clause.watch1 : clause.watch2;

            Literal otherWatch =
                clause.literals[ehWatch1
                    ? clause.watch2
                    : clause.watch1];

            // Se o outro watch é TRUE, a cláusula já está satisfeita.
            if (valor(assignment_, otherWatch) == VarState::TRUE)
            {
                ++i;
                continue;
            }

            // Procurar outro literal que possa substituir o watch falso.
            bool moved = false;

            for (int k = 0; k < clause.literals.size(); ++k)
            {
                
            
                if (k == clause.watch1 || k == clause.watch2)
                    continue;

                if (valor(assignment_, clause.literals[k]) != VarState::FALSE)
                {
                    // O watch deixa de observar o literal falso
                    // e passa a observar o literal livre.
                    falseWatch = k;

                    // Remove a cláusula da lista do literal falso.
                    listaWatches[i] = listaWatches.back();
                    listaWatches.pop_back();

                    // Adiciona a cláusula na lista do novo watch.
                    watches_[clause.literals[falseWatch]].emplace_back(idClausula);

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

            if (valor(assignment_, otherWatch) == VarState::UNSET)
            {
                // Cláusula unitária:
                // o outro watch precisa ser TRUE.
                assign(otherWatch, decision_level_[var(l)]);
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

    assignment_[var(l)] = is_pos(l) ? VarState::TRUE : VarState::FALSE;

    decision_level_[var(l)] = level;
    trail_.push_back(l);
    heuristic_->notify_assigned(l);
}

void DPLLSolver::unassign(Literal l)
{
    // TODO: reverter assignment_[var(l)] para UNSET
    // Notificar heurística

    assignment_[var(l)] = VarState::UNSET;
    heuristic_->notify_unassigned(var(l));
}

void DPLLSolver::backtrack()
{
    // TODO: desfazer todas as valorações do último nível de decisão
    // usando trail_ e trail_lim_ (o literal de decisão é trail_[trail_lim_.back()]).
    // Em seguida, valorar a NEGAÇÃO desse literal de decisão no nível anterior
    // (como implicação, não como nova decisão). Sem essa inversão, a heurística
    // escolheria o mesmo literal de novo e o solver entraria em laço infinito.

    Literal decisao = trail_[trail_lim_.back()];
    int inicio = trail_lim_.back();
    trail_lim_.pop_back();
    while ((int)trail_.size() > inicio)
    {
        unassign(trail_.back());
        trail_.pop_back();
    }
    //Negação da decisão
    assign(neg(decisao), static_cast<int>(trail_lim_.size()));
}

const std::vector<VarState> &DPLLSolver::get_assignment() const
{
    return assignment_;
}