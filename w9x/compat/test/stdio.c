#include <windows.h>
#include <stdio.h>
#include <io.h>
#include <fcntl.h>
int main(void){
  /* trigger the resolver (GetModuleHandleW is thunked) */
  GetModuleHandleW(0);
  fprintf(stderr, "fprintf stderr works\n");
  fprintf(stdout, "fprintf stdout works\n");
  { FILE *fp = _fdopen(_dup(2), "a"); if (fp) { fprintf(fp, "fdopen(dup(2)) works\n"); fclose(fp); } else printf("dup failed\n"); }
  MessageBoxA(0, "done", "stdio test", 0);
  return 0;
}
