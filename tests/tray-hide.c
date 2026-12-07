/* Run only on an isolated X server: a tray icon that hides itself must not
 * start an endless unmap/map loop, and must stay hidden until shown again. */
#define main dwm_main
#include "../dwm.c"
#undef main

static int failures;

/* Handle events the way run() does, for a while; return how many came. */
static int pump(int ms) {
  XEvent ev;
  int handled = 0;
  long long end = monotonicms() + ms;

  while (monotonicms() < end) {
    XSync(dpy, False);
    while (XPending(dpy)) {
      XNextEvent(dpy, &ev);
      if (ev.type >= 0 && ev.type < LASTEvent && handler[ev.type])
        handler[ev.type](&ev);
      if (++handled > 10000)
        return handled;
    }
    usleep(2000);
  }
  return handled;
}

static void set_mapped(Client *icon, long mapped) {
  long info[2] = {0, mapped};
  XEvent event = {0};

  XChangeProperty(dpy, icon->win, xatom[XembedInfo], xatom[XembedInfo], 32,
                  PropModeReplace, (unsigned char *)info, 2);
  event.xproperty.window = icon->win;
  event.xproperty.atom = xatom[XembedInfo];
  propertynotify(&event);
}

static void expect_viewable(Client *icon, int viewable, const char *scenario) {
  XWindowAttributes wa;

  XSync(dpy, False);
  XGetWindowAttributes(dpy, icon->win, &wa);
  if ((wa.map_state == IsViewable) != viewable) {
    fprintf(stderr, "FAIL: %s (map_state=%d)\n", scenario, wa.map_state);
    failures++;
  }
}

static void expect_quiet(int events, const char *scenario) {
  if (events > 100) {
    fprintf(stderr, "FAIL: %s (%d events in 300 ms)\n", scenario, events);
    failures++;
  }
}

int main(void) {
  Client icon = {0};

  if (!getenv("DWM_ISOLATED_X_TEST"))
    die("Refusing to run outside an isolated test server.");
  if (!(dpy = XOpenDisplay(NULL)))
    die("Cannot open test display.");
  checkotherwm();
  setup();
  icon.win = XCreateSimpleWindow(dpy, systray->win, 0, 0, bh, bh, 0, 0, 0);
  XSelectInput(dpy, icon.win, StructureNotifyMask | PropertyChangeMask);
  icon.w = icon.h = bh;
  icon.tags = 1;
  systray->icons = &icon;
  updatesystray();
  pump(100);
  expect_viewable(&icon, 1, "docked icon is shown");

  set_mapped(&icon, 0);
  expect_quiet(pump(300), "hidden icon settles");
  expect_viewable(&icon, 0, "hidden icon stays hidden");

  updatesystray();
  expect_quiet(pump(300), "tray update with a hidden icon settles");
  expect_viewable(&icon, 0, "tray update keeps the icon hidden");

  set_mapped(&icon, 1);
  expect_quiet(pump(300), "shown icon settles");
  expect_viewable(&icon, 1, "icon is shown again");

  /* An icon that unmaps its own window while still mapped by XEmbed is mapped back once. */
  XUnmapWindow(dpy, icon.win);
  expect_quiet(pump(300), "self-unmapped icon settles");
  expect_viewable(&icon, 1, "self-unmapped icon is mapped back");

  systray->icons = NULL;
  XDestroyWindow(dpy, icon.win);
  cleanup();
  XCloseDisplay(dpy);
  if (failures)
    return 1;
  puts("PASS: hiding, showing and self-unmapping a tray icon settle at once");
  return 0;
}
