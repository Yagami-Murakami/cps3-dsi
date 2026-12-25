#undef rd32
#undef rd16
#undef rd8
#undef wr32
#undef wr16
#undef wr8
#undef cyc
static void lock_enter(int i);
#define ENTER(i) lock_enter(i)
