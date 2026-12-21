struct s { int a,b; }; struct s f() { struct s x; x.a = 1; x.b = 2; return(x); } main() { struct s y; y = f(); printf("struct result %d %d\n", y.a, y.b); }
