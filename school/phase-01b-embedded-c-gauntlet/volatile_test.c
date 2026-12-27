void wait_plain(int *flag) {
    while (*flag == 0) { }
}

void wait_volatile(volatile int *flag) {
    while (*flag == 0) { }
}

