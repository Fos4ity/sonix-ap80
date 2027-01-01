// A value with a line break in it, such as a file name off a card, must not
// write lines of its own into the settings file. And several threads may set
// and save at once: the file is whole at every moment, and nothing is lost.
#include <assert.h>
#include <pthread.h>
#include <string.h>

#include "src/system/core/config.c"

#define WRITERS 4
#define ROUNDS 200

static volatile bool writing = true;

static void *writer(void *arg) {
	char key[16];
	snprintf(key, sizeof(key), "thread%d", (int)(long)arg);
	for (int i = 1; i <= ROUNDS; i++) {
		config_set_int("threads", key, i);
		assert(config_save());
	}
	return NULL;
}

// The settings file as the next start would read it: always with its last line.
static void *reader(void *arg) {
	while (writing) {
		FILE *f = fopen(arg, "r");
		assert(f);
		char line[256];
		bool whole = false;
		while (fgets(line, sizeof(line), f)) {
			whole = strcmp(line, "last = here\n") == 0;
		}
		fclose(f);
		assert(whole);
	}
	return NULL;
}

int main(int argc, char **argv) {
	assert(argc == 2);
	char path[512];
	snprintf(path, sizeof(path), "%s/config.ini", argv[1]);
	config_init(path);
	config_set("eq", "preset", "/mine\n[wifi]\nenabled = 1");
	config_set("eq", "bad\nkey", "1");
	config_set("eq", "name", "plain = text");
	assert(config_save());
	config_init(path);
	assert(strcmp(config_get("eq", "preset", ""), "/mine") == 0);
	assert(strcmp(config_get("eq", "name", ""), "plain = text") == 0);
	assert(!config_get("wifi", "enabled", NULL) && !config_get("eq", "key", NULL));

	config_set("threads", "thread0", "0");
	for (int i = 0; i < 100; i++) {
		char key[16];
		snprintf(key, sizeof(key), "key%d", i);
		config_set("filler", key, "a value of some length, to make the writing take a while");
	}
	config_set("zz", "last", "here");
	assert(config_save());
	pthread_t writers[WRITERS], watcher;
	assert(pthread_create(&watcher, NULL, reader, path) == 0);
	for (long i = 0; i < WRITERS; i++) {
		assert(pthread_create(&writers[i], NULL, writer, (void *)i) == 0);
	}
	for (int i = 0; i < WRITERS; i++) {
		pthread_join(writers[i], NULL);
	}
	writing = false;
	pthread_join(watcher, NULL);
	config_init(path);
	for (int i = 0; i < WRITERS; i++) {
		char key[16];
		snprintf(key, sizeof(key), "thread%d", i);
		assert(config_get_int("threads", key, 0) == ROUNDS);
	}
	puts("config: ok");
}
