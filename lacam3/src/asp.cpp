#include "../include/asp.hpp"
#include <clingo.hh>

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

void ASP::ground_function(Clingo::Location const &, char const *name, Clingo::SymbolSpan args, Clingo::SymbolSpanCallback report)
{
  if (std::strcmp(name, "dist") == 0 && args.size() == 2) {
    auto agent = args[0].number();
    auto position = args[1].number();
    report({Clingo::Number(D->get(agent, position))});
  }
  if (std::strcmp(name, "scatter") == 0 && args.size() == 2) {
    auto agent = args[0].number();
    auto position = args[1].number();
    if (scatter != nullptr) {
      auto itr_s = scatter->scatter_data[agent].find(position);
      if (itr_s != scatter->scatter_data[agent].end()) {
        report({Clingo::Number(itr_s->second->id)});
      }
    }
  }
  if (std::strcmp(name, "order") == 0 && args.size() == 1) {
    auto agent = args[0].number();
    report({Clingo::Number(rank[agent])});
  }
  if (std::strcmp(name, "neigh") == 0 && args.size() == 1) {
    auto position = args[0].number();
    Clingo::SymbolVector neigh;
    for (auto const &v : ins->G->V[position]->neighbor)
      neigh.emplace_back(Clingo::Number(v->id));
    report(neigh);
  }
}

bool ASP::set_new_config(const Config &Q_from, Config &Q_to,
                          const std::vector<int> &order)
{
  // prepare order
  rank.assign(N, 0);
  for (int r = 0; r < N; ++r) rank[order[r]] = r;

  // setup control
  Clingo::Control ctl{{"--models=0", "--opt-mode=optN"}};

  // load set facts
  std::ostringstream facts;
  facts << "#defined fixed/2.\n";
  for (int i = 0; i < N; ++i) {
    facts << "agent(" << i << ").";
    facts << "position(" << i << "," << Q_from[i]->id << ").";
    if (Q_to[i] != nullptr)
      facts << "fixed(" << i << "," << Q_to[i]->id << ").";
    facts << "\n";
  }

  ctl.add("base", {}, facts.str().c_str());

  // load the encoding
  ctl.load(encoding.c_str());

  // grounding with functions of needed
  ctl.ground({{"base", {}}}, [this](auto const &loc, char const *name, auto args, auto report) { ground_function(loc, name, args, report); });

  auto handle = ctl.solve();

  // keep the last model (optimal one when optimizing)
  Clingo::SymbolVector symbols;
  bool found = false;
  for (auto const &model : handle) {
    symbols = model.symbols(Clingo::ShowType::Shown);
    found = true;
    // encoding without optimization: first model is a solution
    if (model.cost().empty()) break;
    // optimization: stop as soon as optimality is proven
    if (model.optimality_proven()) break;
  }
  if (!found) return false;  // UNSAT

  for (auto const &atom : symbols) {
    std::cout << atom << " ";
    if (atom.match("next", 2)) {
      Q_to[atom.arguments()[0].number()] =
          ins->G->V[atom.arguments()[1].number()];
    }
  }
  std::cout << std::endl;

  for (int i = 0; i < N; ++i)  // safety: undecided agents stay put
    if (Q_to[i] == nullptr) Q_to[i] = Q_from[i];
  return true;
}
