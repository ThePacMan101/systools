#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define RE "\033[31m"
#define GR "\033[32m"
#define YE "\033[33m"
#define BL "\033[34m"
#define NO "\033[0m"
#define CLR "\x1b[2J\x1b[H"

void usage(char *argv[]) {
    fprintf(stderr, "Usage: %s " BL "[-t DIRECTORY] [OPTION]" NO "...\n",
            argv[0]);
}

void help(char *argv[]) {
    usage(argv);
    fprintf(
        stderr,
        "Organizes all files in a given directory creating subdirectories "
        "based "
        "on\n"
        "file extensions.\n"
        "\n"
        "Available options:\n" BL "  -h\n" NO
        "    Shows this help message.\n" BL "  -n\n" NO
        "    If the command is successfull, show how any files exist in each\n"
        "    directory created.\n" BL "  -s\n" NO
        "    If the command is successfull, show the size of each organized\n"
        "    file in order of size.\n" BL "  -t=DIRECTORY\n" NO
        "    Organizes target directory instead of current directory.\n" BL
        "  -v\n" NO "    Verbose. Shows which extensions were found.\n"
        "\n");
}

bool OPTION_NUMBER_OF_FILES = false;
bool OPTION_SIZES_OF_FILES = false;
bool OPTION_CUSTOM_DIRECTORY = false;
bool OPTION_VERBOSE = false;
char *target_dir = ".";

void parse_args(int argc, char *argv[]) {
    char *options = ":hnst:v";
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, options)) != -1) {
        switch (opt) {
        case 'h': {
            help(argv);
            exit(0);
        } break;
        case 'n': {
            OPTION_NUMBER_OF_FILES = true;
        } break;
        case 's': {
            OPTION_SIZES_OF_FILES = true;
        } break;
        case 't': {
            OPTION_CUSTOM_DIRECTORY = true;
            target_dir = optarg;
        } break;
        case 'v': {
            OPTION_VERBOSE = true;
        } break;
        case ':': {
            fprintf(stderr, RE "'-%c' option requires an argument\n" NO,
                    optopt);
            exit(1);
        } break;
        case '?':
        default: {
            fprintf(stderr, RE "unkown option'-%c'\n" NO, optopt);
            exit(1);
        }
        }
    }
}

char *get_extension(char *file_name) {
    size_t len = strlen(file_name);
    if (len <= 0) {
        fprintf(stderr, RE "invalid file name in directory: empty name\n" NO);
        exit(1);
    }
    size_t initial_pos = len - 1;
    while (initial_pos > 0 && file_name[initial_pos] != '.')
        initial_pos--;

    if (initial_pos == 0)
        return NULL; // no extension found

    return file_name + initial_pos + 1; // +1 to skip the '.'
}

bool check_contains(char list[64][32], char *item, size_t list_size) {
    for (size_t i = 0; i < list_size; ++i)
        if (!strcmp(list[i], item))
            return true;
    return false;
}

int get_idx(char list[64][32], char *item, size_t list_size) {
    for (size_t i = 0; i < list_size; ++i)
        if (!strcmp(list[i], item))
            return i;
    return -1;
}

bool dir_exists(DIR *base, char *dir_name) {
    struct stat st = {0};
    fstatat(dirfd(base), dir_name, &st, 0);
    return S_ISDIR(st.st_mode);
}

int main(int argc, char *argv[]) {

    parse_args(argc, argv);

    if (OPTION_VERBOSE) {
        fprintf(stdout, GR "organizing target dir: " BL "'%s/'" GR " ...\n" NO,
                target_dir);
        fprintf(stdout, "\n");
    }

    DIR *dp = opendir(target_dir);
    if (!dp) {
        fprintf(stderr, RE "could not open '%s/': %s.\n" NO, target_dir,
                strerror(errno));
        exit(1);
    }
    struct dirent *ep;

    char extensions[64][32];
    int n_extensions = 0;
    int n_moved[64] = {0};

    // char file_names_stack[128][FILENAME_MAX] = {0};
    // char  (*file_names_heap)[FILENAME_MAX] = NULL;
    // int   n_files = 0;
    // file_names_heap = calloc(128,sizeof(char[FILENAME_MAX]));
    // int   file_names_heap_max = 128;

    while ((ep = readdir(dp)) != NULL) {
        struct stat st;
        if (fstatat(dirfd(dp), ep->d_name, &st, 0) != 0) {
            fprintf(stderr, RE "could not read file '%s/%s': %s.\n" NO,
                    target_dir, ep->d_name, strerror(errno));
            exit(1);
        }
        if (S_ISDIR(st.st_mode))
            continue; // skip directories

        if (n_extensions >= 64) {
            fprintf(stderr,
                    RE "too many different extensions found, max is 64.\n" NO);
            exit(1);
        }

        char *extension = get_extension(ep->d_name);
        if (extension == NULL) // skip files without extensions
            continue;

        // create dir if it doesn't exist and move file there
        if (!dir_exists(dp, extension)) {
            if (mkdirat(dirfd(dp), extension, 0755 /*-rwxrwxrwx*/) == -1) {
                fprintf(stderr,
                        RE "could not create directory '%s/%s/': %s\n" NO,
                        target_dir, extension, strerror(errno));
                exit(1);
            }
        }
        int subdir_fd = openat(dirfd(dp), extension, O_RDONLY | O_DIRECTORY);
        if (subdir_fd == -1) {
            fprintf(stderr, RE "could not create directory '%s/%s/': %s\n" NO,
                    target_dir, extension, strerror(errno));
            exit(1);
        }
        if (renameat(dirfd(dp), ep->d_name, subdir_fd, ep->d_name) == -1) {
            fprintf(stderr,
                    RE "could not copy file %s into directory '%s/%s/': %s\n",
                    ep->d_name, target_dir, extension, strerror(errno));
            exit(1);
        }
        if (close(subdir_fd) == -1) {
            fprintf(stderr, RE "could not close directory '%s/%s/': %s\n" NO,
                    target_dir, extension, strerror(errno));
            exit(1);
        }

        if (check_contains(extensions, extension, n_extensions)) {
            n_moved[get_idx(extensions, extension, n_extensions)]++;
            continue;
        }

        strncpy(extensions[n_extensions], extension, 32);
        n_moved[n_extensions]++;

        n_extensions++;
    }

    if (OPTION_VERBOSE) {
        if (n_extensions == 0) {
            fprintf(stdout, "Found " BL "0" NO " extensions.\n");
        } else {
            fprintf(stdout, "Found " BL "%d" NO " extension%s: ", n_extensions,
                    n_extensions == 1 ? "" : "s");
            fprintf(stdout, "'%s'", extensions[0]);
            for (int i = 1; i < n_extensions; ++i) {
                fprintf(stdout, ", '%s'", extensions[i]);
            }
            fprintf(stdout, ".\n");
        }
    }

    if (OPTION_NUMBER_OF_FILES) {
        fprintf(stdout, "\n");
        if (n_extensions > 0)
            fprintf(stdout, "Moved: " BL "%d" NO " file%s into " BL "%s/" NO "",
                    n_moved[0], n_moved[0] == 1 ? "" : "s", extensions[0]);
        for (int i = 1; i < n_extensions - 1; ++i) {
            fprintf(stdout,
                    ",\n       " BL "%d" NO " file%s into " BL "%s/" NO "",
                    n_moved[i], n_moved[i] == 1 ? "" : "s", extensions[i]);
        }
        if (n_extensions > 1)
            fprintf(stdout,
                    " and\n       " BL "%d" NO " file%s into " BL "%s/" NO
                    ".\n",
                    n_moved[n_extensions - 1],
                    n_moved[n_extensions - 1] == 1 ? "" : "s",
                    extensions[n_extensions - 1]);
    }
    if (OPTION_SIZES_OF_FILES) {
        fprintf(stdout, "\n");

        int n_files = 0;
        int max = 1024;
        char (*files_heap)[FILENAME_MAX] = NULL;
        char files[128][FILENAME_MAX] = {0};
        size_t *files_sizes_heap = NULL;
        size_t files_sizes[128] = {0};

        for (int i = 0; i < n_extensions; ++i) {
            char *extension = extensions[i];
            int subdir_fd =
                openat(dirfd(dp), extension, O_RDONLY | O_DIRECTORY);
            if (subdir_fd == -1) {
                fprintf(stderr, RE "could not open %s/%s/: %s\n" NO, target_dir,
                        extension, strerror(errno));
                exit(1);
            }
            DIR *subdir = fdopendir(subdir_fd);
            if (subdir == NULL) {
                fprintf(stderr, RE "could not open %s/%s/: %s\n" NO, target_dir,
                        extension, strerror(errno));
                exit(1);
            }
            struct dirent *ep;
            while ((ep = readdir(subdir)) != NULL) {
                struct stat st;
                if (fstatat(dirfd(subdir), ep->d_name, &st, 0) == -1) {
                    fprintf(stderr,
                            RE "could not read dir entry '%s/%s/%s': %s\n" NO,
                            target_dir, extension, ep->d_name, strerror(errno));
                    exit(1);
                }
                if (S_ISDIR(st.st_mode))
                    continue; // skip directories

                if (n_files < 128) {
                    // use the stack whenever possible
                    strncpy(files[n_files], ep->d_name, FILENAME_MAX);
                    files_sizes[n_files++] = st.st_size;
                } else {
                    // if you can't use the stack, allocate a new array on
                    // the heap and use that from now on
                    if (n_files == 128) {
                        // first time, allocate everything and copy the stack
                        files_heap = calloc(max, sizeof(char[FILENAME_MAX]));
                        files_sizes_heap = calloc(max, sizeof(size_t));
                        if (files_heap == NULL || files_sizes_heap == NULL) {
                            fprintf(stderr,
                                    RE "could not show %d files: %s\n" NO,
                                    n_files, strerror(errno));
                            exit(1);
                        }
                        for (int i = 0; i < 128; ++i) {
                            strncpy(files_heap[i], files[i], FILENAME_MAX);
                            files_sizes_heap[i] = files_sizes[i];
                        }
                    } else if (n_files >= max) {
                        // from now on, just realloc when needed
                        max *= 1.5;
                        files_heap = realloc(files_heap,
                                             max * sizeof(char[FILENAME_MAX]));
                        files_sizes_heap =
                            realloc(files_sizes_heap, max * sizeof(size_t));
                    }
                    strncpy(files_heap[n_files], ep->d_name, FILENAME_MAX);
                    files_sizes[n_files++] = st.st_size;
                }
            }
            if (closedir(subdir) == -1) {
                fprintf(stderr,
                        RE "error while closing directory '%s/%s/': %s\n" NO,
                        target_dir, extension, strerror(errno));
                exit(1);
            }
        }

        int indexes_stack[128];
        int *indexes_heap =
            (n_files > 128) ? calloc(n_files, sizeof(int)) : NULL;
        size_t *sizes = (n_files > 128) ? files_sizes_heap : files_sizes;
        char (*names)[FILENAME_MAX] = (n_files > 128) ? files_heap : files;
        int *indexes = (n_files > 128) ? indexes_heap : indexes_stack;
        for (int i = 0; i < n_files; ++i) {
            indexes[i] = i;
        }

        // now sort the arrays
        for (int i = n_files; i > 0; --i) {
            bool sorted = true;
            for (int j = 0; j < i - 1; ++j) {
                if (sizes[indexes[j]] > sizes[indexes[j + 1]]) {
                    sorted = false;
                    int aux = indexes[j];
                    indexes[j] = indexes[j + 1];
                    indexes[j + 1] = aux;
                }
            }
            if (sorted)
                break;
        }
        if(n_files == 0){
            fprintf(stdout, "No files moved.\n");
        }else{
            int largest_size = sizes[indexes[n_files-1]];
            int digits = 0;
            while(largest_size > 0){
                largest_size = largest_size/10;
                digits++;
            }

            fprintf(stdout, "Files moved: ");
            fprintf(stdout, YE "%0*zu" NO " : " BL "%s\n" NO,
            digits,
            sizes[indexes[n_files-1]],
            names[indexes[n_files-1]]);
            for (int i = n_files-2; i >= 0; --i) {
                fprintf(stdout, "             ");
                fprintf(stdout, YE "%0*zu" NO " : " BL "%s\n" NO,
                digits,
                sizes[indexes[i]],
                names[indexes[i]]);
            }
        }

        if (indexes_heap)
            free(indexes_heap);
        if (files_heap)
            free(files_heap);
        if (files_sizes_heap)
            free(files_sizes_heap);
    }

    if (closedir(dp) == -1) {
        fprintf(stderr, RE "error while closing directory '%s/': %s\n" NO,
                target_dir, strerror(errno));
        exit(1);
    }

    return 0;
}
