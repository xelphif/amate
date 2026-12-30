#include "win.h"

int main() {

  struct win *w = win_init();

  win_destroy(w);

  return 0;
}
