#include "../include/asp.hpp"
#include <clingo.hh>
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
  // setup control
  Clingo::Control ctl{{"--models=1"}};

  // load set facts
  std::ostringstream facts;
  for (int i = 0; i < N; ++i) {
    for (size_t j = 0; j < Q_from[i]->neighbor.size(); ++j) {
      facts << "neigh(" << i << "," << Q_from[i]->neighbor[j]->id << ").\n";
    }

    if (Q_to[i] != nullptr)
      facts << "fixed(" << i << "," << Q_to[i]->id << ").\n";
  }

  ctl.add("base", {}, facts.str().c_str());

  // load the encoding
  ctl.load(encoding.c_str());

  auto handle = ctl.solve();
  for (auto const &model : handle) {
    for (auto const &atom : model.symbols(Clingo::ShowType::Shown)) {
      if (atom.match("next", 2)) {
        Q_to[atom.arguments()[0].number()] =
            ins->G->V[atom.arguments()[1].number()];
      }
    }
    for (int i = 0; i < N; ++i)       // safety: undecided agents stay put
      if (Q_to[i] == nullptr) Q_to[i] = Q_from[i];
    return true;
  }
  return false;                       // UNSAT

  // do nothing
  for (int i = 0; i < N; ++i) {
    if (Q_to[i] == nullptr) {
      Q_to[i] = Q_from[i];
    }
  }

  return true;
}
