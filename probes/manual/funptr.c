f() { return(3); } int (*p)() = f; main() { printf("%d\n", (*p)()); }
