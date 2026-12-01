#define _XOPEN_SOURCE 600

#include <stdio.h>
#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <libgen.h>

static void format_rights(mode_t mode, char rights[11])
{
    static const mode_t bits[] = {
        S_IRUSR, S_IWUSR, S_IXUSR,
        S_IRGRP, S_IWGRP, S_IXGRP,
        S_IROTH, S_IWOTH, S_IXOTH
    };

    rights[0] = S_ISDIR(mode) ? 'd' : S_ISREG(mode) ? '-' : '?';
    for (int i = 0; i < 9; ++i)
        rights[i + 1] = (mode & bits[i]) ? "rwx"[i % 3] : '-';
    rights[10] = '\0';
}

int main(int argc, char *argv[])
{
    int result = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: %s file...\n", argv[0]);
        return 1;
    }

    for (int i = 1; i < argc; i++) {
        struct stat st;
        char rights[11];
        char date[32];
        char size[32] = "";
        struct passwd *owner;
        struct group *group;
        struct tm *modified;

        if (lstat(argv[i], &st) == -1) {
            perror(argv[i]);
            result = 1;
            continue;
        }

        format_rights(st.st_mode, rights);

        owner = getpwuid(st.st_uid);
        group = getgrgid(st.st_gid);

        if (S_ISREG(st.st_mode))
            snprintf(size, sizeof(size), "%lld", (long long)st.st_size);

        modified = localtime(&st.st_mtime);
        if (modified == NULL)
            snprintf(date, sizeof(date), "?");
        else
            strftime(date, sizeof(date), "%Y-%m-%d %H:%M", modified);

        printf("%s %4lu %-16s %-16s %12s %s %s\n",
               rights, (unsigned long)st.st_nlink,
               owner ? owner->pw_name : "?",
               group ? group->gr_name : "?",
               size, date, basename(argv[i]));
    }

    return result;
}
