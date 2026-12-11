#ifndef SYNCDOG_FS_COMPAT_H
#define SYNCDOG_FS_COMPAT_H

#ifdef _WIN32

#include <direct.h>
#include <windows.h>

#define SD_MKDIR(path, mode) _mkdir(path)
#define SD_CLEAR_COMMAND "cls"
#define SD_PATH_SEPARATOR '\\'

static inline void sd_sleep_seconds(unsigned int seconds) {
	Sleep(seconds * 1000);
}

#else

#include <sys/stat.h>
#include <unistd.h>

#define SD_MKDIR(path, mode) mkdir(path, mode)
#define SD_CLEAR_COMMAND "clear"
#define SD_PATH_SEPARATOR '/'

static inline void sd_sleep_seconds(unsigned int seconds) {
	sleep(seconds);
}

#endif

static inline int sd_is_path_separator(char c) {
#ifdef _WIN32
	return c == '/' || c == '\\';
#else
	return c == '/';
#endif
}

#endif
