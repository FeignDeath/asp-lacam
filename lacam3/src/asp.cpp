#include "../include/asp.hpp"
#include <clingo.hh>
#include <vector>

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

bool ASP::set_new_config_reuse(const Config &Q_from, Config &Q_to,
                          const std::vector<int> &order, ASPHandle *&slot)
{
  if (slot == nullptr){
    // prepare order
    rank.assign(N, 0);
    for (int r = 0; r < N; ++r) rank[order[r]] = r;

    // check for heuristic
    const std::string heuristic_arg = "--heuristic=" + HEURISTIC;
    std::vector<char const *> args = {"--models=0", "--opt-mode=optN", "--stats=2"};
    if (!HEURISTIC.empty()) args.push_back(heuristic_arg.c_str());

    // load set facts
    std::ostringstream facts;
  facts << "#defined fixed/2.\n";
    for (auto const &m : MODES) facts << m << ".\n";
    for (int i = 0; i < N; ++i) {
      facts << "agent(" << i << ").";
      facts << "position(" << i << "," << Q_from[i]->id << ").";
      facts << "\n";
    }

    slot = new ASPHandle(this, args);

    slot->ctl.add("base", {}, facts.str().c_str());
    slot->ctl.load(encoding.c_str());
    slot->ctl.ground({{"base", {}}}, [this](auto const &loc, char const *name, auto args, auto report) { ground_function(loc, name, args, report); });

    slot->handle = slot->ctl.solve(Clingo::LiteralSpan{}, nullptr, false, true);
    slot->solving = true;
  }

  calls += 1;
  slot->handle.resume();
  auto const &model = slot->handle.model();
  if (!model) {
    delete slot;
    slot = nullptr;
    return false;
  }

    for (auto const &atom : model.symbols(Clingo::ShowType::Shown)) {
      if (atom.match("next", 2)) {
        Q_to[atom.arguments()[0].number()] =
            ins->G->V[atom.arguments()[1].number()];
      }
    }

    for (int i = 0; i < N; ++i)  // safety: undecided agents stay put
      if (Q_to[i] == nullptr) Q_to[i] = Q_from[i];
    return true;
}

bool ASP::set_new_config(const Config &Q_from, Config &Q_to,
                          const std::vector<int> &order)
{
  // prepare order
  rank.assign(N, 0);
  for (int r = 0; r < N; ++r) rank[order[r]] = r;

  // check for heuristic
  const std::string heuristic_arg = "--heuristic=" + HEURISTIC;
  std::vector<char const *> args = {"--models=0", "--opt-mode=optN", "--stats=2"};
  if (!HEURISTIC.empty()) args.push_back(heuristic_arg.c_str());

  // setup control
  Clingo::Control ctl{args};

  // load set facts
  std::ostringstream facts;
  facts << "#defined fixed/2.\n";
  for (auto const &m : MODES) facts << m << ".\n";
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

  // Behavior to output stats and shown atoms on --oneshot
  if (ONESHOT) {
    handle.cancel();  // stop search (we broke out early)
    handle.get();     // wait until solving is fully finished
    if (!found) {
      std::cout << "UNSATISFIABLE" << std::endl;
    }
    for (auto const &atom : symbols) std::cout << atom << " ";
    std::cout << std::endl;

    std::vector<std::tuple<Clingo::Statistics, std::string, int>> stack;
    stack.emplace_back(ctl.statistics(), "", -1);
    while (!stack.empty()) {
      auto [s, key, lvl] = stack.back();
      stack.pop_back();
      std::string ind(lvl > 0 ? lvl * 2 : 0, ' ');
      if (s.type() == Clingo::StatisticsType::Value) {
        std::cout << ind << key << " = " << s.value() << "\n";
      } else if (s.type() == Clingo::StatisticsType::Map) {
        if (!key.empty()) std::cout << ind << key << ":\n";
        std::vector<std::string> keys;
        for (auto const &k : s.keys()) keys.emplace_back(k);
        for (auto it = keys.rbegin(); it != keys.rend(); ++it)
          stack.emplace_back(s[it->c_str()], *it, lvl + 1);
      } else if (s.type() == Clingo::StatisticsType::Array) {
        if (!key.empty()) std::cout << ind << key << ":\n";
        for (size_t i = s.size(); i-- > 0;)
          stack.emplace_back(s[i], "[" + std::to_string(i) + "]", lvl + 1);
      }
    }

    std::exit(0);
  }

  // get stats
  handle.cancel();  // stop search (we broke out early)
  handle.get();     // wait until solving is fully finished
  auto stats = ctl.statistics();
  total_time += stats["summary"]["times"]["total"];
  solving_time += stats["summary"]["times"]["solve"];
  variables += stats["problem"]["generator"]["vars"];
  constraints += stats["problem"]["generator"]["constraints"];
  enumerated_models += stats["summary"]["models"]["enumerated"];
  calls += 1;

  if (!found) {
    return false;  // UNSAT
  }

  for (auto const &atom : symbols) {
    if (atom.match("next", 2)) {
      Q_to[atom.arguments()[0].number()] =
          ins->G->V[atom.arguments()[1].number()];
    }
  }

  for (int i = 0; i < N; ++i)  // safety: undecided agents stay put
    if (Q_to[i] == nullptr) Q_to[i] = Q_from[i];
  return true;
}

ASPHandle::ASPHandle(ASP *_owner, std::vector<char const *> const &args)
  : owner(_owner), ctl(args), handle() {}

ASPHandle::~ASPHandle(){
  if (!solving) return;
  try {
    handle.cancel();
    handle.get();
    auto stats = ctl.statistics();
    owner->total_time += stats["summary"]["times"]["total"];
    owner->solving_time += stats["summary"]["times"]["solve"];
    owner->variables += stats["problem"]["generator"]["vars"];
    owner->constraints += stats["problem"]["generator"]["constraints"];
    owner->enumerated_models += stats["summary"]["models"]["enumerated"];
  } catch (...) {
    // never throw from a destructor
  }
}
