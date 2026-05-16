#ifndef WATCH_QUEUE
#define WATCH_QUEUE

#define QUEUE_PATH "./queue"
#define BUF_LEN (10 * (sizeof(struct inotify_event) + NAME_MAX + 1))
#define DEFAULT_NAME_BUF_NUM 5

int watch_queue_init(void);
void watch_queue_close();
char** watch_queue_dir(ssize_t *);
void watch_queue_dir_free(char **name_buf, ssize_t n);

#endif
