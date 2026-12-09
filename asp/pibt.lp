% get all candidates
cand(A,V) :- position(A,V).
cand(A,@neigh(P)) :- position(A,P).

% select a next accordingly to fixed
next(A,V) :- fixed(A,V).
1 {next(A,V) : cand(A,V)} 1 :- agent(A).

% no swap or vertex conflicts
:- next(A,V), next(B,V), A<B.
:- next(A,V), next(B,W), position(A,W), position(B,W), A<B.

% greedy selection
#minimize{@dist(A,V)@(-@order(A)),A,V:next(A,V)}.
% #heuristic next(A,V) : cand(A,V). [-@dist(A,V), true]

% % Primary: lower order(A) => higher level => decided first (and prefer true)
% #heuristic next(A,V) : agent(A). [-@order(A)@2, true]
%
% % Secondary: among atoms on the same level, lower dist gets a higher initial score
% #heuristic next(A,V) : position(A,V). [-@dist(A,V)@1, true]

#show next/2.
