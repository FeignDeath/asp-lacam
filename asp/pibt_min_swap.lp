% get all candidates
cand(A,V) :- position(A,V).
cand(A,@neigh(V)) :- position(A,V).

% select a next accordingly to fixed
next(A,V) :- fixed(A,V).
1 {next(A,V) : cand(A,V)} 1 :- agent(A).

% no swap or vertex conflicts
:- next(A,V), next(B,V), A<B.
:- next(A,V), next(B,W), position(A,W), position(B,V), A<B.

% greedy selection
#minimize{D@-O: next(A,V), D = @dist(A,V), O = @order(A), not swap_order(A,_)}.
#minimize{D@-O: next(A,V), D = @dist(A,V), O = @order(B), swap_order(A,B)}.

% swap handling
% swap is necessary if two agents want to swap according to their best choices
swap_wanted(A,B) :- cand(A,V), position(B,V), cand(B,W), position(A,W),
  @order(A)<@order(B), not fixed(A,_), not fixed(B,_),
  not D'<=D: cand(A,V'), D'=@dist(A,V'), D=@dist(A,V), V'!=V; % only best V
  not D'<=D: cand(B,W'), D'=@dist(B,W'), D=@dist(B,W), W'!=W. % only best W

% auxillary predicate if an agent is finished and has only one edge out there
finished(V) :- position(A,V), @dist(A,V) = 0, 1 = #count{@neigh(V)}.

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
  W=@neigh(V), W!=U, not finished(W), not position(A,W), not @dist(A,V) = 0.
% pushable if branching is found
pushable(A) :- push(A,V,U),
  2 <= #count{W': W'=@neigh(V), W'!=U, not finished(W'), not position(A,W')}.

% if it is required and possible it is done by switsching order of these two
swap_order(A,B) :- swap_wanted(A,B), not pushable(A), pushable(B).
swap_order(A,B) :- swap_order(B,A).

#show swap_wanted/2.
#show pushable/1.
#show swap_order/2.
#show next/2.
