#define _GNU_SOURCE

#include <unistd.h>
#include <stdio.h>
#include <syslog.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "check_mail_validation.h"
#include "dynamic_plugin_load.h"
#include "set_unix_signal.h"
#include "watch_queue_dir.h"
#include "become_daemon.h"

#define QUEUE_DIR "./queue/"
#define SPAM_DIR "./spam/"
#define PLUGIN_DIR "./plugin/"
#define DELIVERY_DIR "./delivered/"
#define LOG_PATH "./log/log"
#define CONF_PATH "./conf/plugin.conf"

static int load_plugin(){
	FILE *fp = fopen(CONF_PATH, "r");
	char cwd[256];
	if(!fp){
		getcwd(cwd, 256);
		printf("[load_plugin] fopen   %d           %s\n", errno, cwd);
		return -1;
	}

	char plugin_name[256];
	char *plugin_path;

	if(fgets(plugin_name, sizeof(plugin_name), fp) != NULL){
		plugin_name[strcspn(plugin_name, "\r\n")] = '\0';
		int n = asprintf(&plugin_path, "%s%s", PLUGIN_DIR, plugin_name);
		printf("plugin path : %s\n", plugin_path);
		if(n < 0){
			printf("[load_plugin] asprintf\n");
			return -1;
		}

		if(dynamic_plugin_load(plugin_path) == -1){
			printf("[daemon_run] dynamic_plugin_load\n");
			return -1;
		}
		
	}else{
		printf("[load_plugin] fgets\n");
		return -1;
	}

	fclose(fp);

	return 0;
}

static int daemon_init(void){
	printf("[daemon_init] start mail daemon...\n");
	if(become_daemon(BD_NO_CHDIR | BD_NO_CLOSE_FILES | BD_NO_REOPEN_STD_FDS) == -1){
		printf("[daemon_init] becomeDaemon\n");
		return -1;
	}
	
	if(chdir("..") != 0){
		printf("[daemon_init] chdir\n");
		return -1;
	}

	if(set_unix_signal() == -1){
		printf("[daemon_init] set_unix_signal\n");
		return -1;
	}

	int log_fd = open(LOG_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	dup2(log_fd, STDOUT_FILENO);
	close(log_fd);

	return 1;
}

static int daemon_run(void){
	watch_queue_init();

	if(load_plugin() == -1){
		printf("[daemon_run] load_plugin\n");
		return -1;
	}

	while(sigterm_pending != 1){
		if(sighup_pending == 1){
			if(load_plugin() == -1){
				printf("[daemon_run] load_plugin\n");
				return -1;
			}
			sighup_pending = 0;
		}

		errno = 0;
		ssize_t n = 0;
		char **buf = watch_queue_dir(&n);
		if(buf == NULL){
			if(errno == EINTR){
				printf("[daemon_run] recv signal\n");
				continue;
			}
			else{
				printf("[daemon_run] watch_queue_dir\n");
				return -1;
			}
		}

		int err = 0;
		for(ssize_t i=0; i<n; i++){
			char *queue_path = NULL;
			char *spam_path = NULL;
			char *delivery_path = NULL;

			if(asprintf(&queue_path, "%s%s", QUEUE_DIR, buf[i]) < 0){
				queue_path = NULL;
				printf("[daemon_run] asprintf\n");
				err = -1;
				goto iter_cleanup;
			}
			if(asprintf(&spam_path, "%s%s", SPAM_DIR, buf[i]) < 0){
				spam_path = NULL;
				printf("[daemon_run] asprintf\n");
				err = -1;
				goto iter_cleanup;
			}
			if(asprintf(&delivery_path, "%s%s", DELIVERY_DIR, buf[i]) < 0){
				delivery_path = NULL;
				printf("[daemon_run] asprintf\n");
				err = -1;
				goto iter_cleanup;
			}

			if(check_mail_validation(queue_path) == -1){
				printf("%s is invalid mail \n", queue_path);
				goto iter_cleanup;
			}

			if(is_spam(queue_path) == 0){
				printf("%s is spam mail \n", queue_path);
				if(rename(queue_path, spam_path) != 0){
					printf("rename\n %s             %s",queue_path, delivery_path);
					err = -1;
				}
			}else{
				printf("%s is valid mail \n", queue_path);
				if(rename(queue_path, delivery_path) != 0){
					printf("rename\n %s           %s",queue_path, delivery_path);
					err = -1;
				}
			}

iter_cleanup:
			free(queue_path);
			free(spam_path);
			free(delivery_path);
			if(err == -1)
				break;
		}

		watch_queue_dir_free(buf, n);
		if(err == -1)
			return -1;
	}

	return 1;
}

int main(void){
	if(daemon_init() == 1){
		if(daemon_run() != 1){
			printf("daemon run error\n");
			return -1;
		}
	}

	printf("Exit daemon\n");

	return 0;
	
}
