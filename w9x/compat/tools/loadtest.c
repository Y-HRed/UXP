/* loadtest: LoadLibraryA each DLL named on the command line (or in
   dependentlibs.list), in order, and report the result. Win9x diagnostics. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static void try_load(const char *name)
{
    HMODULE m;
    DWORD e;
    SetLastError(0);
    m = LoadLibraryA(name);
    e = GetLastError();
    printf("%-20s %s (error %lu)\n", name, m ? "OK" : "FAILED", e);
    fflush(stdout);
}

int main(int argc, char **argv)
{
    int i;
    SetErrorMode(0);   /* let 9x show its own "missing export" dialogs */
    if (argc > 1) {
        for (i = 1; i < argc; i++) try_load(argv[i]);
    } else {
        char line[MAX_PATH];
        FILE *f = fopen("dependentlibs.list", "r");
        if (!f) { printf("no dependentlibs.list\n"); return 1; }
        while (fgets(line, sizeof line, f)) {
            line[strcspn(line, "\r\n")] = 0;
            if (line[0]) try_load(line);
        }
        fclose(f);
    }
    return 0;
}
