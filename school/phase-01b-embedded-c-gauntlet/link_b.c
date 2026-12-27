extern int shared_var;               /* 'U' until linked with link_a.o! */
extern int counter_fn(void);
/* Try uncommenting later (link error!): extern int private_var; */

int use_both(void) {
    return shared_var + counter_fn();
}

