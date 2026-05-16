#ifndef SET_UNIX_SIGNAL 
#define	SET_UNIX_SIGNAL 
#include <signal.h>

extern volatile sig_atomic_t sighup_pending;
extern volatile sig_atomic_t sigterm_pending;

int set_unix_signal();

#endif
