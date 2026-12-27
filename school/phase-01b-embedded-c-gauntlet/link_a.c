int shared_var = 42;   
static int private_var = 99;         /* file-private -> lowercase 'd' */

static int private_helper(int x) {   /* file-private -> lowercase 't' */
    return x + private_var;
}

int counter_fn(void) {
    static int hits = 0;             /* lives in .bss, NOT on stack! */
    int stack_local = 123;           /* lives on stack, reborn every call */
    hits++;
    (void)stack_local;
    return private_helper(hits);
}

