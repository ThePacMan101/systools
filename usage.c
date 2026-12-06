#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <grp.h>
#include <limits.h>
#include <pwd.h>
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
    fprintf(stderr, "Usage: %s " BL "[OPTION]" NO "...\n", argv[0]);
}

void help(char *argv[]) {
    usage(argv);
    fprintf(stderr,
            "Reports disk usage in each user's home, RAM, running processes,\n"
            "and primary group. Writes the report to 'resources.log'.\n"
            "\n"
            "Available options:\n"
            BL"  -h\n"NO
            "    Shows this help message.\n"
            BL"  -v\n"NO
            "    Verbose. Shows the report in the terminal as well.\n"
            "\n");
}

bool OPTION_VERBOSE = false;
char *log_file = "resources.log";
FILE *log_fp = NULL;

void parse_args(int argc, char *argv[]) {
    char *options = ":hv";
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, options)) != -1) {
        switch (opt) {
        case 'h': {
            help(argv);
            exit(0);
        } break;
        case 'v': {
            OPTION_VERBOSE = true;
        } break;
        case '?':
        default: {
            fprintf(stderr, RE "unknown option '-%c'\n" NO, optopt);
            exit(1);
        }
        }
    }

    if (optind < argc) {
        fprintf(stderr, RE "unexpected argument '%s'\n" NO, argv[optind]);
        usage(argv);
        exit(1);
    }
}

//#define LOG_INFO(...)                   |
//do {                                    |
//    if (log_fp != NULL)                 |
//        fprintf(log_fp, __VA_ARGS__);   |
//    if (OPTION_VERBOSE){                |
//        fprintf(stdout,GR);             |
//        fprintf(stdout, __VA_ARGS__);   |
//        fprintf(stdout,NO);             |
//    }                                   |
//} while (false)

#define LOG_INFO(...)                   \
do{                                     \
   if(log_fp != NULL)                   \
       fprintf(log_fp,__VA_ARGS__);     \
}while(false)

#define PRINT_INFO(...)                 \
do{                                     \
    if(OPTION_VERBOSE)                  \
        fprintf(stdout,__VA_ARGS__);    \
}while(false)


struct process {
    uid_t uid;
    long pid;
    unsigned long rss;
    char name[256];
};

struct disk_cache_entry {
    char path[PATH_MAX];
    unsigned long disk_kib;
    bool ok;
    bool partial;
};

struct disk_cache_entry *disk_cache = NULL;
size_t disk_cache_len = 0;
size_t disk_cache_cap = 0;

bool is_number(const char *s) {
    if (s[0] == '\0')
        return false;
    for (size_t i = 0; s[i] != '\0'; ++i) {
        if (!isdigit((unsigned char)s[i]))
            return false;
    }
    return true;
}

bool read_proc_status(int proc_fd, const char *pid_str, struct process *out) {
    int pid_fd = openat(proc_fd, pid_str, O_RDONLY | O_DIRECTORY);
    if (pid_fd == -1)
        return false;

    int status_fd = openat(pid_fd, "status", O_RDONLY);
    close(pid_fd);
    if (status_fd == -1)
        return false;

    FILE *fp = fdopen(status_fd, "r");
    if (fp == NULL) {
        close(status_fd);
        return false;
    }

    memset(out, 0, sizeof(*out));
    out->pid = strtol(pid_str, NULL, 10);

    bool has_uid = false;
    bool has_name = false;
    char line[512];
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (strncmp(line, "Name:", 5) == 0) {
            char *p = line + 5;
            while (*p == ' ' || *p == '\t')
                p++;
            size_t len = strcspn(p, "\r\n");
            if (len >= sizeof(out->name))
                len = sizeof(out->name) - 1;
            memcpy(out->name, p, len);
            out->name[len] = '\0';
            has_name = true;
        } else if (strncmp(line, "Uid:", 4) == 0) {
            unsigned long ruid = 0;
            unsigned long euid = 0;
            if (sscanf(line + 4, "%lu %lu", &ruid, &euid) == 2) {
                out->uid = (uid_t)euid;
                has_uid = true;
            }
        } else if (strncmp(line, "VmRSS:", 6) == 0) {
            unsigned long rss = 0;
            if (sscanf(line + 6, "%lu", &rss) == 1)
                out->rss = rss;
        }
    }

    fclose(fp);
    return has_uid && has_name;
}

struct process *get_processes(size_t *n_processes) {
    DIR *proc = opendir("/proc");
    if (proc == NULL) {
        fprintf(stderr, RE "could not open '/proc': %s.\n" NO, strerror(errno));
        exit(1);
    }

    struct process *processes = NULL;
    size_t capacity = 0;
    *n_processes = 0;

    struct dirent *ep;
    while ((ep = readdir(proc)) != NULL) {
        if (!is_number(ep->d_name))
            continue;

        struct process proc_info;
        if (!read_proc_status(dirfd(proc), ep->d_name, &proc_info))
            continue;

        if (*n_processes == capacity) {
            capacity = capacity == 0 ? 128 : capacity * 2;
            struct process *more = realloc(processes, capacity * sizeof(*more));
            if (more == NULL) {
                fprintf(stderr, RE "could not store processes: %s.\n" NO,
                        strerror(errno));
                closedir(proc);
                free(processes);
                exit(1);
            }
            processes = more;
        }
        processes[(*n_processes)++] = proc_info;
    }

    if (closedir(proc) == -1) {
        fprintf(stderr, RE "could not close '/proc': %s.\n" NO,
                strerror(errno));
        free(processes);
        exit(1);
    }
    return processes;
}

void scan_dir(DIR *dir, dev_t root_dev, unsigned long long *blocks,
              bool *partial) {
    struct dirent *ep;
    while ((ep = readdir(dir)) != NULL) {
        if (!strcmp(ep->d_name, ".") || !strcmp(ep->d_name, ".."))
            continue;

        struct stat st;
        if (fstatat(dirfd(dir), ep->d_name, &st, AT_SYMLINK_NOFOLLOW) == -1) {
            *partial = true;
            continue;
        }
        if (st.st_dev != root_dev)
            continue;

        *blocks += (unsigned long long)st.st_blocks;

        if (S_ISDIR(st.st_mode)) {
            int sub_fd = openat(dirfd(dir), ep->d_name, O_RDONLY | O_DIRECTORY);
            if (sub_fd == -1) {
                *partial = true;
                continue;
            }
            DIR *subdir = fdopendir(sub_fd);
            if (subdir == NULL) {
                close(sub_fd);
                *partial = true;
                continue;
            }
            scan_dir(subdir, root_dev, blocks, partial);
            closedir(subdir);
        }
    }
}

bool get_disk_usage(const char *home, unsigned long *disk_kib, bool *partial) {
    *disk_kib = 0;
    *partial = false;

    for (size_t i = 0; i < disk_cache_len; ++i) {
        if (strcmp(disk_cache[i].path, home) == 0) {
            *disk_kib = disk_cache[i].disk_kib;
            *partial = disk_cache[i].partial;
            return disk_cache[i].ok;
        }
    }

    bool ok = false;
    struct stat st;
    if (stat(home, &st) == 0 && S_ISDIR(st.st_mode)) {
        int dir_fd = open(home, O_RDONLY | O_DIRECTORY);
        if (dir_fd != -1) {
            DIR *dir = fdopendir(dir_fd);
            if (dir != NULL) {
                unsigned long long blocks = (unsigned long long)st.st_blocks;
                scan_dir(dir, st.st_dev, &blocks, partial);
                closedir(dir);
                *disk_kib = (unsigned long)(blocks / 2);
                ok = true;
            } else {
                close(dir_fd);
            }
        }
    }

    if (strlen(home) < PATH_MAX) {
        if (disk_cache_len == disk_cache_cap) {
            size_t next_cap = disk_cache_cap == 0 ? 32 : disk_cache_cap * 2;
            struct disk_cache_entry *more =
                realloc(disk_cache, next_cap * sizeof(*more));
            if (more != NULL) {
                disk_cache = more;
                disk_cache_cap = next_cap;
            }
        }
        if (disk_cache_len < disk_cache_cap) {
            strncpy(disk_cache[disk_cache_len].path, home, PATH_MAX - 1);
            disk_cache[disk_cache_len].path[PATH_MAX - 1] = '\0';
            disk_cache[disk_cache_len].disk_kib = *disk_kib;
            disk_cache[disk_cache_len].ok = ok;
            disk_cache[disk_cache_len].partial = *partial;
            disk_cache_len++;
        }
    }

    return ok;
}

void report_user(const struct passwd *user, const struct process *processes,
                 size_t n_processes) {
    struct group *group = getgrgid(user->pw_gid);
    unsigned long disk = 0;
    bool partial = false;
    unsigned long ram = 0;
    size_t count = 0;

    LOG_INFO("User: %s (UID %lu)\n", user->pw_name,
             (unsigned long)user->pw_uid);
    PRINT_INFO(GR"User"BL": %s"NO" (UID "YE"%lu"NO")\n", user->pw_name,
                 (unsigned long)user->pw_uid);
    if (group != NULL){
        LOG_INFO("Group: %s (GID %lu)\n", group->gr_name,
                 (unsigned long)user->pw_gid);
        PRINT_INFO(GR"Group"NO":"BL" %s"NO" (GID "YE"%lu"NO")\n", group->gr_name,
                 (unsigned long)user->pw_gid);
    }
    else{
        LOG_INFO("Group: GID %lu\n", (unsigned long)user->pw_gid);
        PRINT_INFO(GR"Group"NO": GID "YE"%lu\n"NO, (unsigned long)user->pw_gid);
    }

    LOG_INFO("Home: %s\n", user->pw_dir);
    PRINT_INFO(GR"Home"NO": "BL"%s\n"NO, user->pw_dir);
    if (get_disk_usage(user->pw_dir, &disk, &partial)) {
        if (partial){
            LOG_INFO("Disk: %lu KiB (partial)\n", disk);
            PRINT_INFO(GR"Disk"NO": "YE"%lu"NO" KiB (partial)\n", disk);
        }
        else{
            LOG_INFO("Disk: %lu KiB\n", disk);
            PRINT_INFO(GR"Disk"NO": "YE"%lu"NO" KiB\n", disk);
        }
    } else {
        LOG_INFO("Disk: unavailable\n");
        PRINT_INFO(GR"Disk"NO": "YE"unavailable\n"NO);
    }

    for (size_t i = 0; i < n_processes; ++i) {
        if (processes[i].uid == user->pw_uid) {
            ram += processes[i].rss;
            count++;
        }
    }

    LOG_INFO("RAM: %lu KiB\n", ram);
    PRINT_INFO(GR"RAM"NO": "YE"%lu"NO" KiB\n", ram);
    LOG_INFO("Processes: %zu\n", count);
    PRINT_INFO(GR"Processes"NO": "YE"%zu\n"NO, count);
    for (size_t i = 0; i < n_processes; ++i) {
        if (processes[i].uid == user->pw_uid){
            LOG_INFO("    %ld %s (%lu KiB)\n", processes[i].pid,
                     processes[i].name, processes[i].rss);
            PRINT_INFO(YE"    %ld"BL" %s"NO" ("YE"%lu"NO" KiB)\n", processes[i].pid,
                                 processes[i].name, processes[i].rss);
        }
    }
    LOG_INFO("\n");
    PRINT_INFO("\n");
}

int main(int argc, char *argv[]) {
    parse_args(argc, argv);

    size_t n_processes = 0;
    struct process *processes = get_processes(&n_processes);

    log_fp = fopen(log_file, "w");
    if (log_fp == NULL) {
        fprintf(stderr, RE "could not open '%s': %s.\n" NO, log_file,
                strerror(errno));
        free(processes);
        exit(1);
    }

    LOG_INFO("Disk usage is measured in each user's home directory.\n");
    PRINT_INFO(BL"Disk usage is measured in each user's home directory.\n"NO);
    LOG_INFO("RAM is the sum of process RSS by effective UID.\n\n");
    PRINT_INFO(BL"RAM is the sum of process RSS by effective UID.\n\n"NO);

    setpwent();
    struct passwd *user;
    while ((user = getpwent()) != NULL)
        report_user(user, processes, n_processes);
    endpwent();

    free(disk_cache);
    free(processes);

    if (ferror(log_fp) || fclose(log_fp) != 0) {
        fprintf(stderr, RE "could not save '%s'.\n" NO, log_file);
        exit(1);
    }

    fprintf(stdout, GR "report written to " BL "'%s'\n" NO, log_file);
    return 0;
}
