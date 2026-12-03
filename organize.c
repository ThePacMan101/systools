#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <getopt.h>
#include <assert.h>
#include <dirent.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>

#define RE  "\033[31m"
#define GR  "\033[32m"
#define BL  "\033[34m"
#define NO  "\033[0m"
#define CLR "\x1b[2J\x1b[H"

void usage(char* argv[]){
    fprintf(stderr,"Usage: %s "BL"[-t DIRECTORY] [OPTION]"NO"...\n",argv[0]);
}

void help(char* argv[]){
    usage(argv);
    fprintf(stderr,
    "Organizes all files in a given directory creating subdirectories based on\n"
    "file extensions.\n"
    "\n"
    "Available options:\n"
    BL"  -h\n"NO
    "    Shows this help message.\n"
    BL"  -n\n"NO
    "    If the command is successfull, show how any files exist in each\n"
    "    directory created.\n"
    BL"  -s\n"NO
    "    If the command is successfull, show the size of each organized\n"
    "    file in order of size.\n"
    BL"  -t=DIRECTORY\n"NO
    "    Organizes target directory instead of current directory.\n"
    BL"  -v\n"NO
    "    Verbose. Shows which extensions were found.\n"
    "\n"
    );
}

bool OPTION_NUMBER_OF_FILES  = false;
bool OPTION_SIZES_OF_FILES   = false;
bool OPTION_CUSTOM_DIRECTORY = false;
bool OPTION_VERBOSE          = false;
char *target_dir = ".";

void parse_args(int argc, char* argv[]){
     char *options = ":hnst:v";
    int opt;
    opterr = 0;
    while((opt = getopt(argc,argv,options))!= -1){
        switch(opt){
            case 'h':{
                help(argv);
                exit(0);
            } break;
            case 'n':{
                OPTION_NUMBER_OF_FILES = true;
            } break;
            case 's':{
                OPTION_SIZES_OF_FILES = true;
            } break;
            case 't':{
                OPTION_CUSTOM_DIRECTORY = true;
                target_dir = optarg;
            } break;
            case 'v':{
                OPTION_VERBOSE = true;
            } break;
            case ':':{
                fprintf(stderr,RE"'-%c' option requires an argument\n"NO,optopt);
                exit(1);
            } break;
            case '?': default:{
                fprintf(stderr,RE"unkown option'-%c'\n"NO,optopt);
                exit(1);
            }
        }
    }
}


// struct dyn_header{
//     size_t max_sz;
//     size_t curr_sz;
// };
// #define dyn_push(arr,x)                                                    |
// do{                                                                        |
//    if((arr) == NULL){                                                      |
//        struct dyn_header *;                                                |
//        head = malloc(sizeof(struct dyn_header) + 32*sizeof((arr)[0]));     |
//        head->max_sz  = 32; /* default initial capacity*/                   |
//        head->curr_sz = 0;                                                  |
//        arr = head+1;                                                       |
//        arr[head->curr_sz++] = (x);                                         |
//    }else{                                                                  |
//        struct dyn_header *head = (struct dyn_header*) ((arr)-1);           |
//        if(head->curr_sz < head->max_sz){                                   |
//            (arr)[head->curr_sz++] = (x);                                   |
//            break;                                                          |
//        }                                                                   |
//        size_t new_sz = 1.5 * head->curr_sz;                                |
//        head = realloc(head,                                                |
//        sizeof(struct dyn_header) + new_sz*sizeof((arr)[0]));               |
//    }                                                                       |
// }while(false)
// #define dyn_size(arr) (((arr)-1)->curr_sz)

char* get_extension( char* file_name){
    size_t len = strlen(file_name);
    if(len <= 0){
        fprintf(stderr,RE"invalid file name in directory: empty name\n"NO);
        exit(1);
    }
    size_t initial_pos = len - 1;
    while(initial_pos > 0 && file_name[initial_pos] != '.')
        initial_pos--;

    if(initial_pos == 0) return NULL; // no extension found

    return file_name+initial_pos+1; // +1 to skip the '.'
}

bool check_contains(char list[64][32],  char *item,size_t list_size){
    for(size_t i = 0 ; i < list_size ; ++i)
        if(!strcmp(list[i],item)) return true;
    return false;
}

int get_idx(char list[64][32],  char *item,size_t list_size){
    for(size_t i = 0 ; i < list_size ; ++i)
        if(!strcmp(list[i],item)) return i;
    return -1;
}

bool dir_exists(DIR* base, char* dir_name){
    struct stat st = {0};
    fstatat(dirfd(base),dir_name,&st,0);
    return S_ISDIR(st.st_mode);
}

int main(int argc, char *argv[]){

    parse_args(argc,argv);

    if(OPTION_VERBOSE){
        fprintf(stdout,GR"organizing target dir: "BL"'%s'"GR" ...\n"NO,target_dir);
        fprintf(stdout,"\n");
    }

    DIR *dp = opendir(target_dir);
    if(!dp){
        fprintf(stderr,RE"could not open '%s': %s.\n"NO,target_dir,strerror(errno));
        exit(1);
    }

    struct dirent *ep;
    char  extensions[64][32];
    int   n_moved[64] = {0};
    int n_extensions = 0;

    while((ep = readdir(dp)) != NULL){
        struct stat st;
        if(fstatat(dirfd(dp),ep->d_name,&st,0) != 0){
            fprintf(stderr,RE"error in file '%s': %s.\n"NO,ep->d_name,strerror(errno));
            exit(1);
        }
        if(S_ISDIR(st.st_mode)) continue; // skip directories

        if(n_extensions >= 64){
            fprintf(stderr,RE"too many different extensions found, max is 64.\n"NO);
            exit(1);
        }

        char *extension = get_extension(ep->d_name);
        if(extension == NULL) // skip files without extensions
            continue;

        // create dir if it doesn't exist and move file there
        if(!dir_exists(dp,extension)){
            if(mkdirat(dirfd(dp),extension,0755/*-rwxrwxrwx*/) == -1){
                fprintf(stderr,RE"error in directory %s: %s\n"NO,extension,
                strerror(errno));
                exit(1);
            }
        }
        int subdir_fd = openat(dirfd(dp),extension,O_RDONLY|O_DIRECTORY);
        if(subdir_fd == -1){
            fprintf(stderr,RE"error in directory %s: %s\n"NO,extension,
            strerror(errno));
            exit(1);
        }
        if(renameat(dirfd(dp),ep->d_name,subdir_fd,ep->d_name) == -1){
            fprintf(stderr,RE"could not copy file %s into directory %s: %s\n",
            ep->d_name,extension,strerror(errno));
            exit(1);
        }
        if(close(subdir_fd) == -1){
            fprintf(stderr,RE"error while closing directory %s: %s\n"NO,extension,
            strerror(errno));
            exit(1);
        }

        if(check_contains(extensions,extension,n_extensions)){
            n_moved[get_idx(extensions,extension,n_extensions)]++;
            continue;
        }

        strncpy(extensions[n_extensions], extension,32);
        n_moved[n_extensions] ++;

        n_extensions++;
    }



    if(OPTION_VERBOSE){
        if(n_extensions == 0){
            fprintf(stdout,"found "BL"0"NO" extensions.\n");
        }else{
            fprintf(stdout,"found "BL"%d"NO" extension%s: ",n_extensions,
            n_extensions==1?"":"s");
            fprintf(stdout,"'%s'",extensions[0]);
            for(int i = 1 ; i < n_extensions ; ++i){
                fprintf(stdout,", '%s'",extensions[i]);
            }
            fprintf(stdout,".\n");
        }
    }

    if(OPTION_NUMBER_OF_FILES){
        fprintf(stdout,"\n");
        if(n_extensions>0)
            fprintf(stdout,"moved: "BL"%d"NO" file%s into "BL"%s/"NO"",
            n_moved[0],n_moved[0]==1?"":"s",extensions[0]);
        for(int i = 1 ; i < n_extensions-1 ; ++i){
            fprintf(stdout,",\n       "BL"%d"NO" file%s into "BL"%s/"NO"",
            n_moved[i],n_moved[i]==1?"":"s",extensions[i]);
        }
        if(n_extensions>1)
            fprintf(stdout," and\n       "BL"%d"NO" file%s into "BL"%s/"NO".",
            n_moved[n_extensions-1],n_moved[n_extensions-1]==1?"":"s",extensions[n_extensions-1]);
    }
    return 0;
}
