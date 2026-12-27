void test_const(void) {
      int a = 1, b = 2;
      const int *p1 = &a;       *p1 = 9; p1 = &b;  /* 1st errors, 2nd OK */
      int *const p2 = &a;       *p2 = 9; p2 = &b;  /* 1st OK, 2nd errors */
      const int *const p3 = &a; *p3 = 9; p3 = &b;  /* BOTH error! */
  }

