/* Run on a separate X server. One broken client must not end the session,
 * an urgent window must show in the bar at once, and the restart file must
 * stay out of /tmp. */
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

static void drain(void) {
  XEvent ev;

  XSync(dpy, False);
  while (XPending(dpy)) {
    XNextEvent(dpy, &ev);
    if (handler[ev.type])
      handler[ev.type](&ev);
    XSync(dpy, False);
  }
}

static Client *newclient(const char *class) {
  Window w = XCreateSimpleWindow(dpy, root, 10, 10, 320, 240, 0, 0, 0);
  XClassHint hint = {.res_name = (char *)class, .res_class = (char *)class};
  XWMHints wmh = {.flags = InputHint, .input = True};
  XWindowAttributes wa;

  XSetClassHint(dpy, w, &hint);
  XSetWMHints(dpy, w, &wmh);
  XSync(dpy, False);
  XGetWindowAttributes(dpy, w, &wa);
  manage(w, &wa);
  drain();
  return wintoclient(w);
}

/* Sum over the tag labels at the left end of the bar. */
static unsigned long barsum(void) {
  unsigned long sum = 0;
  int x, y, w = 0;
  size_t i;
  XImage *image;

  for (i = 0; i < LENGTH(tags); i++)
    w += TAGW(tags[i]);
  XSync(dpy, False);
  image = XGetImage(dpy, selmon->barwin, 0, 0, (unsigned)w, (unsigned)bh,
                    AllPlanes, ZPixmap);
  if (!image)
    return 0;
  for (y = 0; y < bh; y++)
    for (x = 0; x < w; x++)
      sum = sum * 31 + (XGetPixel(image, x, y) & 0xffffff);
  XDestroyImage(image);
  return sum;
}

static void dock(Window icon) {
  XEvent ev = {0};

  ev.xclient.type = ClientMessage;
  ev.xclient.window = systray->win;
  ev.xclient.message_type = netatom[NetSystemTrayOP];
  ev.xclient.format = 32;
  ev.xclient.data.l[1] = SYSTEM_TRAY_REQUEST_DOCK;
  ev.xclient.data.l[2] = (long)icon;
  clientmessage(&ev);
  XSync(dpy, False);
}

static void urgency(void) {
  Client *c = newclient("far");
  XEvent ev = {0};
  unsigned long before;
  Arg second = {.ui = 1 << 1};

  view(&second);
  drain();
  before = barsum();
  ev.xclient.type = ClientMessage;
  ev.xclient.window = c->win;
  ev.xclient.message_type = netatom[NetActiveWindow];
  ev.xclient.format = 32;
  ev.xclient.data.l[0] = 1;
  clientmessage(&ev);
  drain();
  expect(c->isurgent, "activation request did not mark the window urgent");
  expect(barsum() != before, "urgent window on another tag not drawn in bar");
}

static void baddock(void) {
  XWindowAttributes wa;

  dock(root);
  dock(systray->win);
  dock(selmon->barwin);
  dock(wmcheckwin);
  expect(systray->icons == NULL, "own or root window accepted as tray icon");
  XGetWindowAttributes(dpy, root, &wa);
  expect((wa.your_event_mask & SubstructureRedirectMask) != 0,
         "dock request took window management away");
}

static void xerrors(void) {
  /* BadMatch from XReparentWindow: not in xerror's list of known races. */
  XReparentWindow(dpy, root, selmon->barwin, 0, 0);
  XSync(dpy, False);
}

static void session(void) {
  Client *c = newclient("kept");
  struct stat st;
  const char *dir = getenv("XDG_RUNTIME_DIR");

  expect(strncmp(sessionfile, "/tmp/dwm-session", 16) != 0,
         "session file is in /tmp");
  expect(dir && !strncmp(sessionfile, dir, strlen(dir)),
         "session file is not in XDG_RUNTIME_DIR");
  c->tags = 1 << 4;
  saveSession();
  expect(!stat(sessionfile, &st), "session file was not written");
  c->tags = 1;
  restoreSession();
  expect(c->tags == 1 << 4, "tag not restored");
  expect(stat(sessionfile, &st) != 0, "session file left behind");
}

int main(int argc, char **argv) {
  if (!getenv("DWM_ISOLATED_X_TEST")) {
    fputs("set DWM_ISOLATED_X_TEST=1 on a separate X server\n", stderr);
    return 2;
  }
  if (argc != 2 || !(dpy = XOpenDisplay(NULL)))
    return 2;
  checkotherwm();
  setup();
  if (!strcmp(argv[1], "urgency"))
    urgency();
  else if (!strcmp(argv[1], "dock"))
    baddock();
  else if (!strcmp(argv[1], "xerror"))
    xerrors();
  else if (!strcmp(argv[1], "session"))
    session();
  else
    return 2;
  if (!failures)
    printf("PASS: robust %s\n", argv[1]);
  return failures != 0;
}
