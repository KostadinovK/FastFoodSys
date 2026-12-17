/* Temporary directories for tests. The only test file with platform-specific code. */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "test.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <stdint.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

#define TMP_ROOT "tests/tmp"

static int remove_tree(const char *path);

/* Returns 1 if the joined path fits in out[TEST_PATH_MAX]. */
static int join_path(char *out, const char *dir, const char *name) {
    int n = snprintf(out, TEST_PATH_MAX, "%s/%s", dir, name);
    return n > 0 && n < TEST_PATH_MAX;
}

static int is_dot_entry(const char *name) {
    return strcmp(name, ".") == 0 || strcmp(name, "..") == 0;
}

#ifdef _WIN32

static int make_dir(const char *path) {
    return _mkdir(path) == 0;
}

static int dir_exists(const char *path) {
    struct _finddata_t entry;
    intptr_t handle = _findfirst(path, &entry);
    if (handle == -1) {
        return 0;
    }
    _findclose(handle);
    return (entry.attrib & _A_SUBDIR) != 0;
}

static int remove_empty_dir(const char *path) {
    return _rmdir(path) == 0;
}

static int remove_contents(const char *path) {
    char child[TEST_PATH_MAX];
    struct _finddata_t entry;
    intptr_t handle;
    int ok = 1;

    if (!join_path(child, path, "*")) {
        return 0;
    }
    handle = _findfirst(child, &entry);
    if (handle == -1) {
        return 0;
    }
    do {
        if (is_dot_entry(entry.name)) {
            continue;
        }
        if (!join_path(child, path, entry.name)) {
            ok = 0;
        } else if (entry.attrib & _A_SUBDIR) {
            ok = remove_tree(child) && ok;
        } else {
            ok = remove(child) == 0 && ok;
        }
    } while (_findnext(handle, &entry) == 0);
    _findclose(handle);
    return ok;
}

#else

static int make_dir(const char *path) {
    return mkdir(path, 0777) == 0;
}

/* lstat, so a symbolic link is never followed out of tests/tmp. */
static int dir_exists(const char *path) {
    struct stat st;
    return lstat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static int remove_empty_dir(const char *path) {
    return rmdir(path) == 0;
}

static int remove_contents(const char *path) {
    char child[TEST_PATH_MAX];
    struct dirent *entry;
    DIR *dir = opendir(path);
    int ok = 1;

    if (dir == NULL) {
        return 0;
    }
    while ((entry = readdir(dir)) != NULL) {
        if (is_dot_entry(entry->d_name)) {
            continue;
        }
        if (!join_path(child, path, entry->d_name)) {
            ok = 0;
        } else if (dir_exists(child)) {
            ok = remove_tree(child) && ok;
        } else {
            ok = remove(child) == 0 && ok;
        }
    }
    closedir(dir);
    return ok;
}

#endif

static int remove_tree(const char *path) {
    return remove_contents(path) && remove_empty_dir(path);
}

static int is_safe_name(const char *name) {
    const char *allowed = "abcdefghijklmnopqrstuvwxyz"
                          "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                          "0123456789_-";
    return name[0] != '\0' && name[strspn(name, allowed)] == '\0';
}

int test_tmpdir(const char *name, char *buf) {
    char path[TEST_PATH_MAX];

    if (!is_safe_name(name) || !join_path(path, TMP_ROOT, name)) {
        return 0;
    }
    if (!dir_exists(TMP_ROOT) && !make_dir(TMP_ROOT)) {
        return 0;
    }
    if (dir_exists(path) && !remove_tree(path)) {
        return 0;
    }
    if (!make_dir(path)) {
        return 0;
    }
    memcpy(buf, path, sizeof(path));
    return 1;
}

int test_rmdir(const char *path) {
    const char *prefix = TMP_ROOT "/";
    size_t prefix_len = strlen(prefix);

    if (strncmp(path, prefix, prefix_len) != 0 || !is_safe_name(path + prefix_len)) {
        return 0;
    }
    return dir_exists(path) && remove_tree(path);
}
