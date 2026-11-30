#include "../include/asp.hpp"
#include <string>

ASP::ASP(const Instance *_ins, const std::string & encoding, DistTable *_D, Scatter *_scatter)
    : ins(_ins),
      N(ins->N),
      V_size(ins->G->size()),
      D(_D),
      scatter(_scatter),
      encoding(encoding)
{
}

ASP::~ASP() {}

bool ASP::set_new_config(const Config &Q_from, Config &Q_to,
                          const std::vector<int> &order)
{
  // do nothing
  for (int i = 0; i < N; ++i) {
    if (Q_to[i] == nullptr) {
      Q_to[i] = Q_from[i];
    }
  }

  return true;
}
