#pragma once
#include <clingo.hh>
#include <string>
#include "dist_table.hpp"
#include "graph.hpp"
#include "instance.hpp"
#include "scatter.hpp"
#include "utils.hpp"

struct ASP {
  const Instance *ins;

  // flags
  inline static bool ONESHOT = false;
  inline static std::string HEURISTIC = "";

  // solver utils
  const int N;  // number of agents
  const int V_size;
  DistTable *D;

  // scatter
  Scatter *scatter;

  // order
  std::vector<int> rank;  // rank[agent] = position in order, 0 = highest priority

  // asp
  const std::string encoding;

  ASP(const Instance *_ins, const std::string & encoding, DistTable *_D, Scatter *_scatter = nullptr);
  ~ASP();

  bool set_new_config(const Config &Q_from, Config &Q_to,
                      const std::vector<int> &order);
  private:
    void ground_function(Clingo::Location const &loc, char const *name,
                          Clingo::SymbolSpan args,
                          Clingo::SymbolSpanCallback report);
};
