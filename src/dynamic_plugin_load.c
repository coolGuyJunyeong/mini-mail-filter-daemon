#include <stdio.h>
#include <dlfcn.h>
#include <unistd.h>
#include <errno.h>
#include "dynamic_plugin_load.h"

int (*is_spam)(char*) = NULL;
static void *handler = NULL;

int dynamic_plugin_load(char *plugin_name){
	char cwd[256];

	if(handler != NULL){
		dlclose(handler);
	}

        handler = dlopen(plugin_name, RTLD_LAZY);
	
	printf("[dynamic_plugin_load] %s\n", plugin_name);

	if(handler == NULL){
		getcwd(cwd, 256);
		printf("[dynamic_plugin_load] dlopen %s     %s\n", cwd, dlerror());
		return -1;
	}

        *(void**)&is_spam = dlsym(handler, "plugin_is_spam");

	if(is_spam == NULL){
                printf("[dynamic_plugin_load] dlsym\n");
                return -1;
        }


        return 1;
}

