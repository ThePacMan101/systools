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
        "    creates a 'backup<timestamp>.log' file in current directory.\n"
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
FILE *log_fp = NULL;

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

#define LOG_INFO(...)                           \
do{                                             \
    if(OPTION_GENERATE_LOG && log_fp!=NULL)     \
        fprintf(log_fp,__VA_ARGS__);            \
    if(OPTION_VERBOSE) {                        \
        fprintf(stdout,GR);                     \
        fprintf(stdout,__VA_ARGS__);            \
        fprintf(stdout,NO);                     \
    }                                           \
}while(false)

#define LOG_INFO_FAIL(...)                      \
do{                                             \
    if(OPTION_GENERATE_LOG && log_fp!=NULL)     \
        fprintf(log_fp,__VA_ARGS__);            \
    if(OPTION_VERBOSE) {                        \
        fprintf(stdout,RE);                     \
        fprintf(stdout,__VA_ARGS__);            \
        fprintf(stdout,NO);                     \
    }                                           \
}while(false)


int cp(int dst_dirfd, int src_dirfd, const char *name, mode_t mode) {
    int in = openat(src_dirfd, name, O_RDONLY);
    if (in == -1) return -1;

    int out = openat(dst_dirfd, name, O_WRONLY | O_CREAT | O_TRUNC, mode & 0777);
    if (out == -1) { int e = errno; close(in); errno = e; return -1; }

    char buf[4096];
    ssize_t n;
    while ((n = read(in, buf, sizeof buf)) > 0)
        if (write(out, buf, n) != n) { n = -1; break; }

    int e = errno;
    close(in);
    close(out);
    errno = e;
    return n == 0 ? 0 : -1;
}

void copy_file(DIR *dst,DIR *src,char* file_name, int mode, char* srcpath,char* dstpath){
    if(cp( dirfd(dst) , dirfd(src) , file_name , mode) != 0){
        LOG_INFO_FAIL("could not copy '%s/%s' into '%s': %s.\n",
        srcpath,file_name,
        dstpath,
        strerror(errno));
    }
}

void copy_dir(DIR *src, DIR *dst, char srcpath[PATH_MAX], char dstpath[PATH_MAX]){
    struct dirent *ep;
    while((ep = readdir(src)) != NULL){
        struct stat st;
        if(!strcmp(ep->d_name,".") || !strcmp(ep->d_name,".."))
            continue; // skip . and ..

        if(fstatat(dirfd(src),ep->d_name,&st,AT_SYMLINK_NOFOLLOW) == -1){
            LOG_INFO_FAIL("could not read '%s/%s': %s.\n",
            srcpath,ep->d_name,
            strerror(errno));
            continue;
        }

        if(S_ISDIR(st.st_mode)){
            LOG_INFO("copying '%s/%s/' contents to '%s/%s/'.\n",
            srcpath,ep->d_name,
            dstpath,ep->d_name);
            int src_fd = openat(dirfd(src), ep->d_name, O_RDONLY | O_DIRECTORY);
            DIR* subdir_src = (src_fd == -1)? NULL : fdopendir(src_fd);
            if(subdir_src == NULL){
                LOG_INFO_FAIL("could not open '%s/%s/': %s.\n",
                srcpath,ep->d_name,
                strerror(errno));
                continue;
            }
            int dst_fd = openat(dirfd(dst), ep->d_name, O_RDONLY | O_DIRECTORY);
            if(dst_fd == -1 && errno == ENOENT){
                if(mkdirat(dirfd(dst),ep->d_name,st.st_mode & 0777) == 0)
                    dst_fd = openat(dirfd(dst),ep->d_name,O_RDONLY | O_DIRECTORY);
            }
            DIR* subdir_dst = (dst_fd == -1)? NULL : fdopendir(dst_fd);
            if(subdir_dst == NULL){
                LOG_INFO_FAIL("could not open or create '%s/%s/': %s.\n",
                dstpath,ep->d_name,
                strerror(errno));
                if(dst_fd != -1) close(dst_fd);
                closedir(subdir_src);
                continue;
            }
            char subdir_srcpath[PATH_MAX];
            char subdir_dstpath[PATH_MAX];
            snprintf(subdir_srcpath,PATH_MAX,"%s/%s",srcpath,ep->d_name);
            snprintf(subdir_dstpath,PATH_MAX,"%s/%s",dstpath,ep->d_name);

            copy_dir(subdir_src,subdir_dst,subdir_srcpath,subdir_dstpath);

            if(subdir_src) if(closedir(subdir_src) == -1){
                LOG_INFO_FAIL("could not close '%s/%s/': %s.\n",
                srcpath,ep->d_name,
                strerror(errno));
            }
            if(subdir_dst) if(closedir(subdir_dst) == -1){
                LOG_INFO_FAIL("could not close '%s/%s/': %s.\n",
                dstpath,ep->d_name,
                strerror(errno));
            }

        } else if(S_ISREG(st.st_mode)){
            LOG_INFO("copying '%s/%s' to '%s/%s'.\n",
            srcpath,ep->d_name,
            dstpath,ep->d_name);
            copy_file(dst,src,ep->d_name, st.st_mode,srcpath,dstpath);
        }else{
            continue;
        }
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

    char log_file_name[FILENAME_MAX];
    snprintf(log_file_name,sizeof(log_file_name),"backup%s.log",timestamp_buff);
    if(OPTION_GENERATE_LOG){
        int log_dir_fd  = open(log_dir,O_RDONLY | O_DIRECTORY);
        if(log_dir_fd == -1){
            fprintf(stderr,RE"could not open '%s/': %s\n"NO,
            log_dir,
            strerror(errno));
            exit(1);
        }

        int log_fd = openat(log_dir_fd,log_file_name,O_WRONLY|O_CREAT|O_TRUNC,0644);
        if(log_fd == -1){
            fprintf(stderr,RE"could not open '%s/%s': %s\n"NO,
            log_dir,
            log_file_name,
            strerror(errno));
            exit(1);
        }
        log_fp = fdopen(log_fd,"w");
        if(log_fp == NULL){
            fprintf(stderr,RE"could not open '%s/%s': %s.\n"NO,
            log_dir,
            log_file_name,
            strerror(errno));
            exit(1);
        }
        if(close(log_dir_fd) == -1){
            fprintf(stderr,RE"could not close '%s/': %s\n"NO,
            log_dir,
            strerror(errno));
            exit(1);
        }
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
    if(mkdir(dest_dir,0755) == -1 && errno != EEXIST){
        fprintf(stderr,RE"could not create '%s/': %s.\n"NO,
        dest_dir,strerror(errno));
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

    copy_dir(orig_dir_p,dest_dir_p,orig_dir,dest_dir);

    if(log_fp != NULL && fclose(log_fp) != 0){
        fprintf(stderr,RE"could not close '%s/%s': %s\n"NO,
        log_dir,
        log_file_name,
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
