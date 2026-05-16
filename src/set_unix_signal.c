#include <unistd.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

#include "set_unix_signal.h"

volatile sig_atomic_t sighup_pending = 0;
volatile sig_atomic_t sigterm_pending = 0;

void sighup_handler(int n){
	sighup_pending = 1;
}

void sigterm_handler(int n){
	sigterm_pending = 1;
}

int set_unix_signal(){
	struct sigaction sa;

	memset(&sa, 0, sizeof(sa));
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;

	sa.sa_handler = sighup_handler;
	if(sigaction(SIGHUP, &sa, NULL) == -1){
		printf("[set_unix_signal] sigaction SIGHUP\n");
		return -1;
	}

	sa.sa_handler = sigterm_handler;
	if(sigaction(SIGTERM, &sa, NULL) == -1){
		printf("[set_unix_signal] sigaction SIGTERM\n");
		return -1;
	}

	return 0;
}
