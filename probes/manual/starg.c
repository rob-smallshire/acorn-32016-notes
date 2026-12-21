struct s { int a,b; }; clr(x) struct s x; { x.a = 0; } main() { struct s y; y.a = 7; clr(y); printf("struct arg %d\n", y.a); }
