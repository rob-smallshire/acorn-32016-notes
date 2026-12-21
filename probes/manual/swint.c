main() { unsigned short u; int n; n = -8; u = 0xFF00; switch ((int)u) { case 0xFF00: printf("switch int ok\n"); break; default: printf("switch int wrong\n"); } printf("var shift %d\n", n >> 1); }
