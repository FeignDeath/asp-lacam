% --- Base same for all encodings ---
% get all candidates
cand(A,V) :- position(A,V).
cand(A,@neigh(V)) :- position(A,V).

% select a next accordingly to fixed
next(A,V) :- fixed(A,V).
1 {next(A,V) : cand(A,V)} 1 :- agent(A).

% no swap or vertex conflicts
:- next(A,V), next(B,V), A<B.
:- next(A,V), next(B,W), position(A,W), position(B,V), A<B.

#show next/2.


% --- Imitate PIBT with minimization ---
% greedy selection
#defined pibt/0.
#defined min/0.
#minimize{D@-O: next(A,V), D = @dist(A,V), O = @order(A), not swap_order(A,_), pibt, min}.
#minimize{D@-O: next(A,V), D = @dist(A,V), O = @order(B), swap_order(A,B), pibt, min}.


% --- Imitate PIBT with heuristic ---
% greedy selection
#defined heu/0.
number_agents(N) :- N = {agent(A)}, pibt, heu.
max_dist(D+1) :- D = #max{D': cand(A,V), D'=@dist(A,V)}, pibt, heu.
#heuristic next(A,V) : cand(A,V), D=@dist(A,V), O=@order(A), number_agents(N), max_dist(D'), not swap_order(A,_), pibt, heu. [(N-O)*D' - D, true]
#heuristic next(A,V) : cand(A,V), D=@dist(A,V), O=@order(B), number_agents(N), max_dist(D'), swap_order(A,B), pibt, heu. [(N-O)*D' - D, true]


% --- Optimize the sum of costs ---
% greedy selection
#defined sum/0.
#defined min/0.
#minimize{D: next(A,V), D = @dist(A,V), sum, min}.


% --- Use sum of costs as a heuristic ---
% greedy selection
#defined heu/0.
max_dist(A,D+1) :- D = #max{D': cand(A,V), D'=@dist(A,V)}, agent(A), sum, heu.
#heuristic next(A,V) : cand(A,V), D=@dist(A,V), max_dist(A,D'), sum, heu. [D'-D, true]


% --- Imitate PIBTs swap handling ---
#defined pibt_swap/0.
% swap handling
% swap is necessary if two agents want to swap according to their best choices
swap_wanted(A,B) :- cand(A,V), position(B,V), cand(B,W), position(A,W),
  @order(A)<@order(B), not fixed(A,_), not fixed(B,_), pibt_swap,
  not D'<=D: cand(A,V'), D'=@dist(A,V'), D=@dist(A,V), V'!=V; % only best V
  not D'<=D: cand(B,W'), D'=@dist(B,W'), D=@dist(B,W), W'!=W. % only best W

% auxillary predicate if an agent is finished and has only one edge out there
finished(V) :- position(A,V), @dist(A,V) = 0, 1 = #count{@neigh(V)}, pibt_swap.

% simulate pushing push(agent, to V, from U)
% start
push(A,V,U) :- cand(A,V), swap_wanted(A,_), position(A,U),
  not D'<D: cand(A,V'), D'=@dist(A,V'), D=@dist(A,V). % best V
push(A,V,U) :- cand(A,V), swap_wanted(_,A), position(A,U),
  not D'<D: cand(A,V'), D'=@dist(A,V'), D=@dist(A,V). % best V
% recursion
% push while there is only one way and not on goal and one way is best cell
push(A,W,V) :- push(A,V,U),
  1 = #count{W': W'=@neigh(V), W'!=U, not finished(W'), not position(A,W')},
  W=@neigh(V), W!=U, not finished(W), not position(A,W), @dist(A,V) != 0.
% pushable if branching is found
pushable(A) :- push(A,V,U),
  2 <= #count{W': W'=@neigh(V), W'!=U, not finished(W'), not position(A,W')}.

% if it is required and possible it is done by switching order of these two
swap_order(A,B) :- swap_wanted(A,B), not pushable(A), pushable(B).
swap_order(A,B) :- swap_order(B,A).


% --- swap handling searching for shortest resolution ---
#defined shortest_swap/0.
% swap is necessary if two agents want to swap according to their best choices
pull(A,B,(W,V),(V,W)) :- cand(A,V), position(B,V), cand(B,W), position(A,W),
  A<B, not fixed(A,_), not fixed(B,_), shortest_swap,
  not D'<=D: cand(A,V'), D'=@dist(A,V'), D=@dist(A,V), V'!=V; % only best V
  not D'<=D: cand(B,W'), D'=@dist(B,W'), D=@dist(B,W), W'!=W. % only best W

% auxillary predicate if an agent is finished and has only one edge out there
finished(V) :- position(A,V), @dist(A,V) = 0, 1 = #count{@neigh(V)}, shortest_swap.

% simulate push and pull (from the perspective of a) recursivly
push(A,B,(U,V),(W',W)) :- pull(A,B,(U,V),(W,X)),
  1 = #count{T: T=@neigh(W), T!=X, not finished(T), not position(B,T)},
  W'=@neigh(W), W'!=X, not finished(W'), not position(B,W').
pull(A,B,(U',U),(W,X)) :- push(A,B,(U,V),(W,X)),
  1 = #count{T: T=@neigh(U), T!=V, not finished(T), not position(A,T)},
  U'=@neigh(U), U'!=V, not finished(U'), not position(A,U').
% if in one direction more choices are found, terminate the search
next(A,V2) :- pull(A,B,(U,V),(W,X)), pull(A,B,(V1,V2),(V2,V1)),
  2 <= #count{T: T=@neigh(W), T!=X, not finished(T), not position(B,T)}.
next(B,V1) :- push(A,B,(U,V),(W,X)), pull(A,B,(V1,V2),(V2,V1)),
  2 <= #count{T: T=@neigh(U), T!=V, not finished(T), not position(A,T)}.
