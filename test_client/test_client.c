#define _GNU_SOURCE

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <json-c/json.h>

#define QUEUE_DIR "./queue/"
#define TMP_DIR "./"
#define INPUT_BUF_SIZE 1024
#define CONTENT_BUF_SIZE 8192

static int read_line(const char *prompt, char *buf, size_t size){
	printf("%s", prompt);
	fflush(stdout);

	if(fgets(buf, size, stdin) == NULL){
		printf("[read_line] fgets\n");
		return -1;
	}

	buf[strcspn(buf, "\r\n")] = '\0';

	if(buf[0] == '\0'){
		printf("[read_line] empty input\n");
		return -1;
	}

	return 0;
}

static int read_content(char *buf, size_t size){
	printf("content (end with a single '.' on a line):\n");
	fflush(stdout);

	buf[0] = '\0';
	size_t used = 0;
	char line[INPUT_BUF_SIZE];

	while(fgets(line, sizeof(line), stdin) != NULL){
		if(strcmp(line, ".\n") == 0 || strcmp(line, ".\r\n") == 0)
			break;

		size_t line_len = strlen(line);
		if(used + line_len + 1 > size){
			printf("[read_content] content too long\n");
			return -1;
		}

		memcpy(buf + used, line, line_len);
		used += line_len;
		buf[used] = '\0';
	}

	if(used == 0){
		printf("[read_content] empty content\n");
		return -1;
	}

	if(used > 0 && buf[used - 1] == '\n')
		buf[used - 1] = '\0';

	return 0;
}

static int build_mail_json(const char *to, const char *from, const char *subject, const char *content, const char *mail_path, const char *tmp_path){
	struct json_object *root = json_object_new_object();
	if(root == NULL){
		printf("[build_mail_json] json_object_new_object\n");
		return -1;
	}

	json_object_object_add(root, "to", json_object_new_string(to));
	json_object_object_add(root, "from", json_object_new_string(from));
	json_object_object_add(root, "subject", json_object_new_string(subject));
	json_object_object_add(root, "content", json_object_new_string(content));

	if(json_object_to_file_ext(tmp_path, root, JSON_C_TO_STRING_PRETTY) != 0){
		printf("[build_mail_json] json_object_to_file_ext   %s\n", tmp_path);
		json_object_put(root);
		return -1;
	}

	json_object_put(root);

	if(rename(tmp_path, mail_path) != 0){
		printf("[build_mail_json] rename   %s -> %s\n", tmp_path, mail_path);
		unlink(tmp_path);
		return -1;
	}

	return 0;
}

int main(void){
	char to[INPUT_BUF_SIZE];
	char from[INPUT_BUF_SIZE];
	char subject[INPUT_BUF_SIZE];
	char content[CONTENT_BUF_SIZE];

	if(read_line("to: ", to, sizeof(to)) == -1){
		printf("[main] read_line to\n");
		return -1;
	}

	if(read_line("from: ", from, sizeof(from)) == -1){
		printf("[main] read_line from\n");
		return -1;
	}

	if(read_line("subject: ", subject, sizeof(subject)) == -1){
		printf("[main] read_line subject\n");
		return -1;
	}

	if(read_content(content, sizeof(content)) == -1){
		printf("[main] read_content\n");
		return -1;
	}

	if(strchr(subject, '/') != NULL){
		printf("[main] subject must not contain '/'\n");
		return -1;
	}

	char *mail_path = NULL;
	if(asprintf(&mail_path, "%s%s.mail", QUEUE_DIR, subject) < 0){
		printf("[main] asprintf\n");
		return -1;
	}

	char *tmp_path = NULL;
	if(asprintf(&tmp_path, "%s.%s.mail.%d.tmp", TMP_DIR, subject, (int)getpid()) < 0){
		printf("[main] asprintf\n");
		free(mail_path);
		return -1;
	}

	if(build_mail_json(to, from, subject, content, mail_path, tmp_path) == -1){
		printf("[main] build_mail_json\n");
		free(mail_path);
		free(tmp_path);
		return -1;
	}

	printf("mail queued : %s\n", mail_path);

	free(mail_path);
	free(tmp_path);
	return 0;
}
