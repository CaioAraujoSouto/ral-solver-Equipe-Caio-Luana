#include "heuristic.h"
#include <cmath>
#include <limits>

void JeroslowWang::init(const FormulaInfo &f)
{
    // TODO: inicializar score_ com tamanho 2 * (f.num_vars + 1)
    // Para cada cláusula c e cada literal l em c:
    //   score_[l] += pow(2.0, -(double)c.size())
    score_.resize(2 * (f.num_vars + 1));
    for (Clause clause : f.clauses)
    {
        for (Literal lit : clause)
        {
            score_[lit] += pow(2.0, -(double)clause.size());
        }
    }
}

Literal JeroslowWang::choose_literal(const std::vector<VarState> &assignment)
{
    // TODO: percorrer score_ e retornar o literal com maior score
    // cuja variável ainda esteja UNSET em assignment.
    // Retornar -1 se não houver variável livre.
    double maior = 0;
    int i = -1;
    int indiceMaior = -1;
    for (double aux : score_)
    {
        i++;
        if (aux > maior && assignment[i] == VarState::UNSET)
        {
            maior = aux;
            indiceMaior = i;
        }
    }
    return indiceMaior;
}