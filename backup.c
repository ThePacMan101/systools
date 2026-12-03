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
#include <time.h>

#define RE "\033[31m"
#define GR "\033[32m"
#define YE "\033[33m"
#define BL "\033[34m"
#define NO "\033[0m"
#define CLR "\x1b[2J\x1b[H"

void usage(char *argv[]) {
    fprintf(stderr, "Usage: %s " BL "[OPTION]... ORIGDIR DESTDIR" NO "\n",argv[0]);
    fprintf(stderr, "   or  %s " BL "[OPTION]... ORIGDIR" NO "\n",argv[0]);
}

void help(char *argv[]) {
    usage(argv);
    fprintf(
        stderr,
        "Creates a backup of files in a directory."
        "\n"
        "Available options:\n"
        BL "  -h\n"NO
        "    Shows this help message.\n"
        BL"  -t=LOG_DIRECTORY\n"NO
        "    must be used with "BL"-l"NO" flag. Changes the log location to\n"
        "    "BL"LOG_DIRECTORY"NO".\n"
        BL"  -l\n"NO
        "    creates a 'backup<timestamp>.log' file in origin directory.\n"
        BL"  -v\n"NO
        "    Verbose. Shows detailed information.\n"
        "\n");
}

bool OPTION_GENERATE_LOG = false;
bool OPTION_CUSTOM_LOG_DIRECTORY = false;
bool OPTION_VERBOSE = false;
char orig_dir[PATH_MAX] = {0};
char dest_dir[PATH_MAX] = {0};
char log_dir [PATH_MAX] = {0};
char timestamp_buff[128] = {0}; // to use in logfile name

void parse_args(int argc, char *argv[]) {
    char *options = ":hlt:v";
    int opt;
    opterr = 0;
    strncpy(log_dir,".",2);
    while ((opt = getopt(argc, argv, options)) != -1) {
        switch (opt) {
            case 'h': {
                help(argv);
                exit(0);
            } break;
            case 'l': {
                OPTION_GENERATE_LOG = true;
            } break;
            case 't': {
                OPTION_CUSTOM_LOG_DIRECTORY = true;
                size_t len = strlen(optarg);
                if(len >= sizeof(log_dir)){
                    fprintf(stderr, RE "log directory name is too long. Max is %d\n" NO,PATH_MAX);
                    exit(1);
                }
                strncpy(log_dir,optarg,strlen(optarg));
            } break;
            case 'v': {
                OPTION_VERBOSE = true;
            } break;
            case ':': {
                fprintf(stderr, RE "'-%c' option requires an argument\n" NO,optopt);
                exit(1);
            } break;
            case '?':
            default: {
                fprintf(stderr, RE "unkown option'-%c'\n" NO, optopt);
                exit(1);
            }
        }
    }

    if(OPTION_CUSTOM_LOG_DIRECTORY && ! OPTION_GENERATE_LOG){
        fprintf(stderr,RE"-t option requires -l option aswell.\n"NO);
        exit(1);
    }

    if(optind == argc-1){
        size_t len = strlen(argv[optind]);
        if(len >= sizeof(orig_dir)){
            fprintf(stderr, RE "origin directory name is too long. Max is %d\n" NO,PATH_MAX);
            exit(1);
        }
        strncpy(orig_dir,argv[optind],len);
        int n = snprintf(dest_dir,sizeof(dest_dir),"./%s.backup",orig_dir);
        if (n < 0 || (size_t)n >= sizeof dest_dir) {
            fprintf(stderr, RE "target directory name is too long. Max is %d\n" NO,PATH_MAX);
            exit(1);
        }
    }else if(optind == argc-2){
        size_t len_orig = strlen(argv[optind]);
        size_t len_dest = strlen(argv[optind+1]);
        if(len_orig >= sizeof(orig_dir)){
            fprintf(stderr, RE "origin directory name is too long. Max is %d\n" NO,PATH_MAX);
            exit(1);
        }
        if(len_dest >= sizeof(dest_dir)){
            fprintf(stderr, RE "target directory name is too long. Max is %d\n" NO,PATH_MAX);
            exit(1);
        }
        strncpy(orig_dir,argv[optind],strlen(argv[optind]));
        strncpy(dest_dir,argv[optind+1],strlen(argv[optind+1]));
    }else{
        fprintf(stderr,RE"missing file operand.\n"NO);
        fprintf(stderr,RE"try "BL"\"%s -h\".\n"NO,argv[0]);
        exit(1);
    }
}

int main(int argc, char *argv[]) {
    time_t now = time(NULL);
    strftime(timestamp_buff,sizeof(timestamp_buff),"%Y%m%d%H%M%S",localtime(&now));

    parse_args(argc, argv);

    if (OPTION_VERBOSE) {
        fprintf(stdout, GR"backing up "BL"'%s/'"GR" into "BL"'%s/'"NO" "GR"\n"NO,
        orig_dir,dest_dir);
        if(OPTION_GENERATE_LOG){
            fprintf(stdout, GR"logging result into "BL"'%s/backup%s.log'"NO""NO,
            log_dir,
            timestamp_buff);

        }
        fprintf(stdout, "\n");
    }

    int orig_dir_fd = open(orig_dir,O_RDONLY | O_DIRECTORY);
    if(orig_dir_fd == -1){
        fprintf(stderr,RE"could not open '%s/': %s\n"NO,
        orig_dir,
        strerror(errno));
        exit(1);
    }
    DIR* orig_dir_p = fdopendir(orig_dir_fd);
    if(orig_dir_p == NULL){
        fprintf(stderr,RE"could not open '%s/': %s\n"NO,
        orig_dir,
        strerror(errno));
        exit(1);
    }
    int dest_dir_fd = open(dest_dir,O_RDONLY | O_DIRECTORY);
    if(dest_dir_fd == -1){
        fprintf(stderr,RE"could not open '%s/': %s\n"NO,
        dest_dir,
        strerror(errno));
        exit(1);
    }
    DIR* dest_dir_p = fdopendir(dest_dir_fd);
    if(dest_dir_p == NULL){
        fprintf(stderr,RE"could not open '%s/': %s\n"NO,
        dest_dir,
        strerror(errno));
        exit(1);
    }

    if(closedir(orig_dir_p) == -1){
        fprintf(stderr,RE"could not close '%s/': %s\n"NO,
        orig_dir,
        strerror(errno));
        exit(1);
    }
    if(closedir(dest_dir_p) == -1){
        fprintf(stderr,RE"could not close '%s/': %s\n"NO,
        dest_dir,
        strerror(errno));
        exit(1);
    }
    return 0;
}
