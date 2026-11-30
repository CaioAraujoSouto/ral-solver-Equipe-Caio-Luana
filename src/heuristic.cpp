#include "heuristic.h"
#include <cmath>
#include <limits>

void JeroslowWang::init(const FormulaInfo& f) {
    // TODO: inicializar score_ com tamanho 2 * (f.num_vars + 1)
    // Para cada cláusula c e cada literal l em c:
    //   score_[l] += pow(2.0, -(double)c.size())
    score_.assign(2 * (f.num_vars + 1), 0.0);
    for (const Clause& c: f.clauses){
        for(Literal l:c){
            score_[l] += pow(2.0, -(double)c.size());
        }
        
    }
}

Literal JeroslowWang::choose_literal(const std::vector<VarState>& assignment) {
    // TODO: percorrer score_ e retornar o literal com maior score
    // cuja variável ainda esteja UNSET em assignment.
    // Retornar -1 se não houver variável livre.
    int melhor = -1;
    double melhorScore = std::numeric_limits<double>::lowest();
    for(int l = 2; l< (int)score_.size(); ++l){
        if(assignment[var(l)] != VarState:: UNSET) continue;

        if(score_[l]> melhorScore) {
            melhor = l;
            melhorScore = score_[l] ;

        }
    }
    return melhor;
}