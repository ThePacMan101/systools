#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <getopt.h>
#include <assert.h>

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
    "\n"
    );
}

bool OPTION_NUMBER_OF_FILES  = false;
bool OPTION_SIZES_OF_FILES   = false;
bool OPTION_CUSTOM_DIRECTORY = false;
char *target_dir = ".";

void parse_args(int argc, char* argv[]){
    const char *options = ":hnst:";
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

int main(int argc, char *argv[]){
    // fprintf(stderr,CLR); // TODO REMOVE

    parse_args(argc,argv);


    printf("organizing target dir: %s...\n",target_dir);

    // printf("Hello World!\n");
    // return 0;
}
