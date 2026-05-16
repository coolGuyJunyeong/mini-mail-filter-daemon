#define _GNU_SOURCE

#include <unistd.h>
#include <stdio.h>
#include <sys/inotify.h>
#include <limits.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "watch_queue_dir.h"

static int inotify_fd;
static int is_watch_queue_init = 0;

int watch_queue_init(){
	inotify_fd = inotify_init();
	if(inotify_fd == -1){
                printf("[watch_queue_init] inotify\n");
                return -1;
        }

	uint32_t mask = IN_CREATE | IN_MOVED_TO;

        int wd = inotify_add_watch(inotify_fd, QUEUE_PATH, mask);

        if(wd == -1){
                printf("[watch_queue_init] inotify_add_watch\n");
                return -1;
        }

	is_watch_queue_init = 1;

	return 1;
}

void watch_queue_close(){
	if(is_watch_queue_init == 1){
		close(inotify_fd);
		inotify_fd = -1;
	}

	is_watch_queue_init = 0;

	return;
}

void watch_queue_dir_free(char **name_buf, ssize_t n){
	if(name_buf == NULL)
		return;
	for(ssize_t i = 0; i < n; i++)
		free(name_buf[i]);
	free(name_buf);
}

char** watch_queue_dir(ssize_t *buf_num){
	if(is_watch_queue_init == 0){
		printf("[watch_queue_dir] watch_queue_init() must be called first.\n");
		return NULL;
	}

	char buf[BUF_LEN];
	*buf_num = 0;

	ssize_t num_read = read(inotify_fd, buf, BUF_LEN);

	if(num_read <= 0){
		if(errno == EINTR)
			return NULL;
		else{
			printf("[watch_queue_dir] read\n");
			return NULL;
		}
	}

	ssize_t capacity = DEFAULT_NAME_BUF_NUM;
	char **name_buf = (char **)malloc(sizeof(char *) * capacity);
	if(name_buf == NULL){
		printf("[watch_queue_dir] malloc\n");
		return NULL;
	}

	for(char *p = buf; p < buf + num_read;){
		struct inotify_event *event = (struct inotify_event *)p;

		if(*buf_num >= capacity){
			ssize_t new_capacity = capacity * 2;
			char **tmp_buf = (char **)realloc(name_buf, sizeof(char *) * new_capacity);
			if(tmp_buf == NULL){
				printf("[watch_queue_dir] realloc\n");
				watch_queue_dir_free(name_buf, *buf_num);
				return NULL;
			}
			name_buf = tmp_buf;
			capacity = new_capacity;
		}

		name_buf[*buf_num] = strdup(event->name);
		if(name_buf[*buf_num] == NULL){
			printf("[watch_queue_dir] strdup\n");
			watch_queue_dir_free(name_buf, *buf_num);
			return NULL;
		}

		(*buf_num)++;
		p += sizeof(struct inotify_event) + event->len;
	}

	return name_buf;
}
