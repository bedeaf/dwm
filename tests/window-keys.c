/* Run on a separate X server: urgent jump, last hidden window, window to the
 * next tag, sticky windows, keyboard move/resize and placing of new
 * floating windows. */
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

static Client *open_(const char *class, int x, int y, Window parent, int dialog,
                     long flags) {
  Window w = XCreateSimpleWindow(dpy, root, x, y, 300, 200, 0, 0, 0);
  XClassHint hint = {.res_name = (char *)class, .res_class = (char *)class};
  XSizeHints size = {.flags = flags};
  XWindowAttributes wa;

  XSetClassHint(dpy, w, &hint);
  if (flags)
    XSetWMNormalHints(dpy, w, &size);
  if (parent)
    XSetTransientForHint(dpy, w, parent);
  if (dialog)
    XChangeProperty(dpy, w, netatom[NetWMWindowType], XA_ATOM, 32,
                    PropModeReplace,
                    (unsigned char *)&netatom[NetWMWindowTypeDialog], 1);
  XSync(dpy, False);
  XGetWindowAttributes(dpy, w, &wa);
  manage(w, &wa);
  drain();
  return wintoclient(w);
}

/* What the user sees: is the window inside the screen on the server? */
static int onscreen(Client *c) {
  XWindowAttributes wa;

  drain();
  XGetWindowAttributes(dpy, c->win, &wa);
  return wa.map_state == IsViewable && wa.x >= 0 && wa.x < sw;
}

static void go(int n) {
  view(&(Arg){.ui = 1U << (n - 1)});
  drain();
}

static unsigned int shown(void) {
  return selmon->tagset[selmon->seltags] & TAGMASK;
}

static void press(KeySym sym, unsigned int mod) {
  XEvent ev = {0};

  ev.xkey.type = KeyPress;
  ev.xkey.display = dpy;
  ev.xkey.window = ev.xkey.root = root;
  ev.xkey.keycode = XKeysymToKeycode(dpy, sym);
  ev.xkey.state = mod;
  keypress(&ev);
  drain();
}

int main(void) {
  Client *a, *b, *c, *d, *e;
  int x, y, w, h;

  if (!getenv("DWM_ISOLATED_X_TEST") || !(dpy = XOpenDisplay(NULL))) {
    fputs("set DWM_ISOLATED_X_TEST=1 on a separate X server\n", stderr);
    return 2;
  }
  checkotherwm();
  setup();
  a = open_("a", 0, 0, None, 0, 0);
  b = open_("b", 0, 0, None, 0, 0);

  /* Nothing to do: no crash, no change. */
  press(XK_u, Mod1Mask);
  press(XK_h, Mod1Mask | ShiftMask);
  expect(shown() == 1 && selmon->sel == b, "idle keys changed something");

  /* Urgent window on another tag. */
  go(4);
  c = open_("c", 0, 0, None, 0, 0);
  seturgent(a, 1);
  press(XK_u, Mod1Mask);
  expect(selmon->sel == a && shown() == 1 && onscreen(a),
         "Alt+u did not go to the urgent window");
  expect(!a->isurgent, "urgent flag left on");

  /* Hidden windows come back newest first; other tags after this one. */
  focus(a);
  press(XK_h, Mod1Mask);
  expect(selmon->sel == b, "focus after hide");
  press(XK_h, Mod1Mask);
  expect(HIDDEN(a) && HIDDEN(b), "windows not hidden");
  press(XK_h, Mod1Mask | ShiftMask);
  expect(!HIDDEN(b) && HIDDEN(a) && selmon->sel == b && onscreen(b),
         "last hidden window did not come back first");
  go(4);
  press(XK_h, Mod1Mask | ShiftMask);
  expect(!HIDDEN(a) && shown() == 1 && selmon->sel == a,
         "hidden window on another tag did not come back");

  /* Window to the neighbour tag and back, wrapping around. */
  press(XK_x, Mod1Mask | ShiftMask);
  expect(a->tags == 2 && shown() == 2 && selmon->sel == a && onscreen(a) &&
             !onscreen(b), "window did not move to the next tag");
  press(XK_z, Mod1Mask | ShiftMask);
  press(XK_z, Mod1Mask | ShiftMask);
  expect(a->tags == 1U << (LENGTH(tags) - 1) && shown() == a->tags,
         "moving left from the first tag did not wrap");
  press(XK_x, Mod1Mask | ShiftMask);
  expect(a->tags == 1 && shown() == 1, "moving right did not wrap");

  /* Sticky. */
  focus(a);
  press(XK_c, Mod1Mask | ShiftMask);
  expect(a->issticky && selmon->sel == a, "Alt+Shift+c did not stick");
  go(4);
  expect(onscreen(a) && onscreen(c), "sticky window not on the other tag");
  expect(selmon->sel == c, "sticky window took the focus of the tag");
  go(5);
  expect(onscreen(a) && selmon->sel == a, "sticky window alone not focused");
  saveSession();
  a->issticky = 0;
  restoreSession();
  expect(a->issticky && a->tags == 1, "sticky lost over a restart");
  press(XK_c, Mod1Mask | ShiftMask);
  expect(!a->issticky && !onscreen(a), "window did not go back to its tag");
  go(1);
  expect(onscreen(a), "window missing on its own tag");

  /* Session file of a dwm without the sticky field. */
  {
    FILE *f = fopen(sessionfile, "w");
    fprintf(f, "S 0\nM 0 1 1 0\nC %lu 4 0\n", b->win);
    fclose(f);
    restoreSession();
    expect(b->tags == 4 && !b->issticky, "old session file not read");
    b->tags = 1;
    arrange(selmon);
  }

  /* Placing: no position asked, asked by hint, over the parent. */
  d = open_("d", 0, 0, None, 1, 0);
  expect(abs(d->x + d->w / 2 - (selmon->wx + selmon->ww / 2)) <= 3 &&
             abs(d->y + d->h / 2 - (selmon->wy + selmon->wh / 2)) <= 3,
         "new dialog not centered");
  e = open_("e", 0, 0, None, 1, USPosition);
  expect(e->x == 0 && e->y == 0, "asked position ignored");
  unmanage(e, 0);
  e = open_("e", 500, 300, None, 1, 0);
  expect(e->x == 500 && e->y == 300, "given position ignored");
  unmanage(e, 0);
  e = open_("e", 0, 0, a->win, 0, 0);
  expect(abs(e->x + e->w / 2 - (a->x + a->w / 2)) <= 3, "not over its parent");
  unmanage(e, 0);
  drain();

  /* Keyboard move and resize; edges hold; tiled windows stay. */
  focus(d);
  x = d->x, y = d->y, w = d->w, h = d->h;
  press(XK_Right, Mod1Mask | ControlMask);
  press(XK_Up, Mod1Mask | ControlMask);
  expect(d->x == x + 40 && d->y == y - 40 && d->w == w && d->h == h,
         "keyboard move");
  press(XK_Right, Mod1Mask | ControlMask | ShiftMask);
  press(XK_Up, Mod1Mask | ControlMask | ShiftMask);
  expect(d->w == w + 40 && d->h == h - 40 && d->x == x + 40, "keyboard resize");
  for (x = 0; x < 100; x++)
    press(XK_Left, Mod1Mask | ControlMask);
  expect(d->x == selmon->wx && selmon->sel == d, "left edge or focus lost");
  for (x = 0; x < 100; x++) {
    press(XK_Right, Mod1Mask | ControlMask | ShiftMask);
    press(XK_Down, Mod1Mask | ControlMask);
  }
  expect(d->x == selmon->wx && d->w + 2 * d->bw <= selmon->ww &&
             d->y + d->h + 2 * d->bw <= selmon->wy + selmon->wh,
         "window left the screen");
  for (x = 0; x < 100; x++)
    press(XK_Left, Mod1Mask | ControlMask | ShiftMask);
  expect(d->w >= 40, "window shrunk to nothing");
  focus(a);
  x = a->x, w = a->w;
  press(XK_Right, Mod1Mask | ControlMask);
  expect(a->x == x && a->w == w, "tiled window moved");

  if (!failures)
    puts("PASS: urgent, restore, shift, sticky, placing, nudge");
  return failures != 0;
}
