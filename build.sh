gcc -g -o ./bin/test ./src/check_mail_validation.c ./src/dynamic_plugin_load.c ./src/set_unix_signal.c ./src/watch_queue_dir.c ./src/main.c ./src/become_daemon.c $(pkg-config --cflags -libs json-c) -I./include -ldl
gcc -g -o ./bin/test_client ./test_client/test_client.c $(pkg-config --cflags -libs json-c)

