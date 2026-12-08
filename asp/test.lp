% candidate moves: neighbors or stay
cand(A,@neigh(P)) :- position(A,P).
cand(A,P) :- position(A,P).

% each agent picks exactly one next vertex
{ next(A,V) : cand(A,V) } = 1 :- agent(A).

% respect fixed assignments
:- fixed(A,V), not next(A,V).

% vertex collision
:- next(A,V), next(B,V), A < B.

% swap collision
:- next(A,Q), next(B,P), position(A,P), position(B,Q), A < B.

% scatter: preferred next vertex (atom vanishes if no scatter entry)
% scatter_next(A,V) :- position(A,P), V = @scatter(A,P).

% prefer following scatter paths (priority 2), fall back to distance (priority 1)
% #maximize { 1@2,A : next(A,V), scatter_next(A,V) }.
#minimize { @dist(A,V)@1,A : next(A,V) }.

#show next/2.
% #show dist(A,V,N) : cand(A,V), N = @dist(A,V).
% #show order(A,@order(A)) : agent(A).
