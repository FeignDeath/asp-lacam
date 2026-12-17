#pragma once
#include <clingo.hh>
#include <string>
#include "dist_table.hpp"
#include "graph.hpp"
#include "instance.hpp"
#include "scatter.hpp"

struct ASP {
  const Instance *ins;

  // statistics
  double total_time = 0;
  double solving_time = 0;
  long variables = 0;
  long constraints = 0;
  int enumerated_models = 0;
  int calls = 0;

  // flags
  inline static bool ONESHOT = false;
  inline static std::string HEURISTIC = "";
  inline static std::vector<std::string> MODES = {};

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
