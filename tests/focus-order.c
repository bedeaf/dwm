/* Run on a separate X server: real setup(), manage(), focus(), unmanage().
 * _DWM_FOCUS_ORDER on the root must list clients most recently focused
 * first, so a switcher (~/.local/bin/wins) can show them in that order. */
#define main dwm_main
#include "../dwm.c"
#undef main

static int failures;

static void expect(int ok, const char *message) {
  if (!ok) {
    fprintf(stderr, "FAIL: %s\n", message);
    failures++;
  }
}

static Window newwindow(const char *class) {
  Window window = XCreateSimpleWindow(dpy, root, 10, 10, 320, 240, 0, 0, 0);
  XClassHint hint = {.res_name = (char *)class, .res_class = (char *)class};
  XSetClassHint(dpy, window, &hint);
  XStoreName(dpy, window, class);
  return window;
}

static Client *managewindow(Window window) {
  XWindowAttributes attributes;
  XSync(dpy, False);
  XGetWindowAttributes(dpy, window, &attributes);
  manage(window, &attributes);
  XSync(dpy, False);
  return wintoclient(window);
}

/* Reads the property into order[]; returns the count, -1 if absent. */
static int readorder(Window *order, int max) {
  Atom type;
  int format, i;
  unsigned long count, after;
  unsigned char *data = NULL;

  XSync(dpy, False);
  if (XGetWindowProperty(dpy, root, XInternAtom(dpy, "_DWM_FOCUS_ORDER", False),
                         0, 1024, False, XA_WINDOW, &type, &format, &count,
                         &after, &data) != Success || type != XA_WINDOW) {
    if (data)
      XFree(data);
    return -1;
  }
  for (i = 0; i < (int)count && i < max; i++)
    order[i] = ((Window *)data)[i];
  XFree(data);
  return (int)count;
}

static int same(Window *order, int n, Window x, Window y, Window z) {
  Window want[3] = {x, y, z};
  int i, len = z ? 3 : y ? 2 : 1;

  if (n != len)
    return 0;
  for (i = 0; i < len; i++)
    if (order[i] != want[i])
      return 0;
  return 1;
}

int main(void) {
  Window order[16];
  Client *a, *b, *c;
  int n;

  if (!getenv("DWM_ISOLATED_X_TEST"))
    die("Refusing to run outside an isolated test server.");
  if (!(dpy = XOpenDisplay(NULL)))
    die("Cannot open test display.");
  checkotherwm();
  setup();
  expect(readorder(order, 16) == -1, "no clients: property absent");

  a = managewindow(newwindow("one"));
  b = managewindow(newwindow("two"));
  c = managewindow(newwindow("three"));
  expect(a && b && c, "three clients managed");
  if (!a || !b || !c)
    return 1;

  focus(a);
  focus(c);
  n = readorder(order, 16);
  expect(same(order, n, c->win, a->win, b->win),
         "after focus(a), focus(c): order is c, a, b");

  focus(b);
  n = readorder(order, 16);
  expect(same(order, n, b->win, c->win, a->win),
         "after focus(b): order is b, c, a");

  unmanage(c, 0);
  n = readorder(order, 16);
  expect(n == 2 && order[0] != None, "after unmanage(c): two left");
  expect(same(order, n, b->win, a->win, 0) || same(order, n, a->win, b->win, 0),
         "after unmanage(c): c is gone");

  unmanage(a, 0);
  unmanage(b, 0);
  expect(readorder(order, 16) == -1, "all unmanaged: property absent");

  cleanup();
  XCloseDisplay(dpy);
  if (failures)
    return 1;
  puts("focus-order: ok");
  return 0;
}
