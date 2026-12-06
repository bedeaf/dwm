/* Run on a separate X server. _NET_ACTIVE_WINDOW from a pager (source 2,
 * as xdotool windowactivate and `wins` send it) brings the window to the
 * front: its tag is viewed and a hidden window is shown. A request from an
 * application (source 1) must not switch tags; it only sets the urgent hint. */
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

static Client *managewindow(const char *class) {
  XWindowAttributes attributes;
  XClassHint hint = {.res_name = (char *)class, .res_class = (char *)class};
  Window window = XCreateSimpleWindow(dpy, root, 10, 10, 320, 240, 0, 0, 0);

  XSetClassHint(dpy, window, &hint);
  XStoreName(dpy, window, class);
  XSync(dpy, False);
  XGetWindowAttributes(dpy, window, &attributes);
  manage(window, &attributes);
  XSync(dpy, False);
  return wintoclient(window);
}

static void activaterequest(Client *c, long source) {
  XEvent event = {0};

  event.xclient.type = ClientMessage;
  event.xclient.window = c->win;
  event.xclient.message_type = netatom[NetActiveWindow];
  event.xclient.format = 32;
  event.xclient.data.l[0] = source;
  event.xclient.data.l[1] = CurrentTime;
  clientmessage(&event);
  XSync(dpy, False);
}

static unsigned int viewed(void) { return selmon->tagset[selmon->seltags]; }

int main(void) {
  Client *far, *app, *hidden, *here;
  Window farwin, appwin, hiddenwin, herewin;
  Arg first = {.ui = 1 << 0};

  if (!getenv("DWM_ISOLATED_X_TEST"))
    die("Refusing to run outside an isolated test server.");
  if (!(dpy = XOpenDisplay(NULL)))
    die("Cannot open test display.");
  checkotherwm();
  setup();

  here = managewindow("here");
  far = managewindow("far");
  app = managewindow("app");
  hidden = managewindow("hidden");
  if (!here || !far || !app || !hidden)
    die("Test windows were not managed.");
  /* The lowest tag wins when a window sits on several. */
  far->tags = (1 << 2) | (1 << 5);
  app->tags = 1 << 3;
  arrange(selmon);
  focus(here);
  expect(viewed() == (1 << 0) && !ISVISIBLE(far) && !ISVISIBLE(app),
         "fixture: far and app are on other tags");

  activaterequest(far, 2);
  expect(viewed() == (1 << 2), "pager request views the window's lowest tag");
  expect(selmon->sel == far, "pager request focuses the window");

  view(&first);
  focus(here);
  activaterequest(app, 1);
  expect(viewed() == (1 << 0), "application request does not switch tags");
  expect(selmon->sel == here, "application request does not take focus");
  expect(app->isurgent, "application request sets the urgent hint");

  hidewin(hidden);
  arrange(selmon);
  focus(here);
  expect(HIDDEN(hidden), "fixture: window is hidden");
  activaterequest(hidden, 2);
  expect(!HIDDEN(hidden), "pager request shows a hidden window");
  expect(selmon->sel == hidden, "pager request focuses the shown window");

  farwin = far->win;
  appwin = app->win;
  hiddenwin = hidden->win;
  herewin = here->win;
  unmanage(far, 0);
  unmanage(app, 0);
  unmanage(hidden, 0);
  unmanage(here, 0);
  XDestroyWindow(dpy, farwin);
  XDestroyWindow(dpy, appwin);
  XDestroyWindow(dpy, hiddenwin);
  XDestroyWindow(dpy, herewin);
  cleanup();
  XCloseDisplay(dpy);
  if (!failures)
    puts("PASS: pager activation views the tag and unhides; applications only get urgency");
  return failures ? 1 : 0;
}
