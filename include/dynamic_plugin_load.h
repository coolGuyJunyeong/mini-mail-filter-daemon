#ifndef DYNAMIC_PLUGIN_LOAD
#define DYNAMIC_PLUGIN_LOAD

extern int (*is_spam)(char *file_name);

int dynamic_plugin_load(char *plugin_name);

#endif
