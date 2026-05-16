#include <unistd.h>
#include <stdio.h>
#include <json-c/json.h>
#include <ctype.h>
#include <string.h>
#include <stdbool.h>
#include "check_mail_validation.h"

static bool is_local_char(char c) {
	if (isalnum((unsigned char)c)) 
		return true;
	return strchr(".!#$%&'*+/=?^_`{|}~-", c) != NULL;
}

static bool is_domain_char(char c) {
	return isalnum((unsigned char)c) || c == '-' || c == '.';
}

static bool is_email_practical(const char *s) {
	if (!s || !*s) 
		return false;
	size_t len = strlen(s);
	if (len > 254) 
		return false;                  

	const char *at = strchr(s, '@');
	if (!at || strchr(at + 1, '@')) 
		return false; 

	size_t local_len = at - s;
	if (local_len == 0 || local_len > 64) 
		return false;  

	for (size_t i = 0; i < local_len; i++) {
		if (!is_local_char(s[i])) 
			return false;
	}
	if (s[0] == '.' || s[local_len - 1] == '.') 
		return false;
	if (strstr(s, "..") && (strstr(s, "..") < at)) 
		return false; 

	const char *domain = at + 1;
	size_t domain_len = len - local_len - 1;
	if (domain_len == 0 || domain_len > 253) 
		return false;
	if (*domain == '.' || *domain == '-') 
		return false;
	if (domain[domain_len - 1] == '.' || domain[domain_len - 1] == '-') 
		return false;

	bool has_dot = false;
	for (size_t i = 0; i < domain_len; i++) {
		if (!is_domain_char(domain[i])) 
			return false;
		if (domain[i] == '.') {
			has_dot = true;
			if (i + 1 < domain_len && (domain[i+1] == '.' || domain[i+1] == '-')) 
				return false;
		}
	}
	if (!has_dot) 
		return false;   


	return true;
}

int check_mail_validation(const char *mail_path){
	struct json_object *root = json_object_from_file(mail_path);

	if(!root){
		printf("[check_mail_validation] %s     json_object_from_file\n", mail_path);
		return -1;
	}	

	struct json_object *to, *from;
	json_object_object_get_ex(root, "to", &to);
	json_object_object_get_ex(root, "from", &from);

	if(!is_email_practical(json_object_get_string(to))){
		printf("[check_mail_validation] %s   Invalid \"To\" address \n", mail_path);	
		json_object_put(root);
		return -1;
	}

	if(!is_email_practical(json_object_get_string(from))){
		printf("[check_mail_validation] %s   Invalid \"From\" address \n", mail_path);	
		json_object_put(root);
		return -1;
	}

	json_object_put(root);
	return 0;
}
