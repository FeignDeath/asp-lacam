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
#minimize{D@-O: next(A,V), D = @dist(A,V), O = @order(A)}.
% #minimize{@dist(A,V)@(-@order(A)),A,V:next(A,V)}.

#show next/2.
