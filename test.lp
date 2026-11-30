next(A,V) :- fixed(A,V).
1 {next(A,V): neigh(A,V)} 1 :- not fixed(A,_).

#show next/2.
