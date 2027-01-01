# dwm

My daily window manager on Void Linux. Based on dwm 6.3 and the terror-dwm fork, with a bottom bar, per-tag layouts and a monochrome palette.

![dwm desktop](assets/desktop.png)

## Improvements

- Per-tag layout state, a scratchpad terminal, hide/show and clickable window tabs.
- Status2d drawing and status text on every monitor; clickable battery and clock areas.
- Stable tray ordering, including native XEmbed and bridged StatusNotifier icons.
- Bar labels use application names instead of document or terminal titles.
- Automatic terminal swallowing on Linux, including terminals sharing urxvtd.
- A window list (`Alt+g`): pick any window and dwm brings it to the front, switching its tag and monitor and unhiding it. Pager requests (`_NET_ACTIVE_WINDOW` source 2) do this; applications still only get the urgent hint, so they cannot steal focus.
- The bar floats with the same gap as the windows, and a window alone on a tag keeps the gap too. `Alt+y` turns the gaps off.
- Sticky windows stay on every tag. New floating windows without a position open in the middle of their parent or the screen.
- The mouse works on the bar: drag a title onto a tag to move the window there; the wheel changes the tag, the focused window or the volume, depending on what is under the pointer.
- An X error is logged and dwm keeps running, so one refused request no longer ends the session. Broken tray requests are refused, and the restart file lives in the private runtime directory instead of `/tmp`.
- `_DWM_SLIDE` on a window tells a compositor which way it moves on a tag change (1 from the right, 2 from the left). [void-config](https://github.com/bedeaf/void-config) has the matching picom rules. `_DWM_FOCUS_ORDER` on the root window lists the windows, last focused first.
- Tests cover bar-label privacy and 720 tray docking permutations. Separate X11 tests exercise pointer grabs and tray stacking.

## Build and use

Requires a C compiler, make, Xlib, Xft, Xinerama and XRes development headers. On Void:

```sh
sudo xbps-install -S base-devel libX11-devel libXft-devel libXinerama-devel libXres-devel
make
make test
sudo make install
```

Read `config.h` before compiling. `config.def.h` contains the same defaults. Add `exec dwm` to the end of your X session startup file. The companion [Void configuration](https://github.com/merthium/void-config) includes a small `.xinitrc` and slstatus.

`Alt` is the modifier. `Alt+a` opens a terminal, `Alt+p` opens dmenu, `Alt+j/k` changes focus, `Alt+1–9` changes tags, `Alt+h` hides a window, `Alt+Shift+s` restores hidden windows, and `Alt+grave` toggles the scratchpad. `Alt+Shift+l` locks the screen and `Alt+Shift+q` exits.

Program keys: `Alt+s` browser, `Alt+e` file explorer (SpaceFM), `Alt+d` documents, `Alt+n` nvim, `Alt+r` resources (btop), `Alt+o` music (ymuse), `Alt+g` go to a window. Everything else starts from `Alt+p`.

Window keys: `Alt+w` puts any window on the whole screen and back, `Alt+z` and `Alt+x` go to the tag on the left and right, `Alt+y` turns the gaps off and on, and `Alt+v` resets the master width. `Alt+Shift+z` and `Alt+Shift+x` take the window along to the next tag, `Alt+Shift+c` makes it sticky, `Alt+Shift+h` brings back the window hidden last, and `Alt+u` goes to the window that asks for attention. `Alt+Ctrl+arrows` move a floating window; with `Shift` they resize it.

`Alt+d` runs `pdf`, a dmenu list of the PDF, EPUB, CBZ and XPS files under your home folder: the ones opened last come first, then the newest. The pick opens in [sioyek](https://sioyek.info). `PDF_DIRS` limits the folders searched.

Optional commands: urxvt, dmenu, spacefm, ymuse, mpc (with mpd), xdotool and xprop (for `wins`), loginctl, btop, nvim, sioyek and fd (for `pdf`), xdg-open, pactl, brightnessctl, flameshot, upower and cal. Adjust the launchers and battery device for your machine. Personal helper commands have been replaced with standard programs. Fonts: Fragment Mono and Lilex Nerd Font Mono; change `fonts` if needed.

The X11 tests must run on a separate X server with `DWM_ISOLATED_X_TEST=1`; they are not part of `make test`.

## Terminal swallowing

On Linux, a GUI application launched from a terminal automatically takes its
tile. Closing the application restores the terminal. For example, run
`feh image.png` or `nsxiv image.png` in urxvt. No wrapper or shell hook is needed.

`swallowautomatic` enables this behavior. `terminalapps` lists lowercase
WM_CLASS names. The application or one of its ancestors must inherit `WINDOWID`,
and its local PID must be available through XRes. dwm reads `/proc/PID/environ`
and follows `PPid` in `/proc/PID/status` through up to 64 ancestors, so programs
that clear their environment can still use the launching shell's terminal ID. Using the
window ID rather than the terminal's PID keeps urxvtc windows distinct even
when they share one urxvtd process. New terminal windows and transient dialogs
are excluded; an already swallowing terminal does not swallow another window.
Programs that reuse an existing process, or lose both their terminal ancestry
and `WINDOWID`, may open separately. The existing `_BETTER_SWALLOW` registration interface remains
available for explicit swallowing.

`tests/swallow` checks real XRes PID lookup, two terminals sharing a process,
replacement tile geometry, and terminal restoration on an isolated X server.
The `--sanitized-test` case verifies a GUI process that drops `WINDOWID` while
its launcher retains the terminal identity.

## Credits

Based on [suckless dwm](https://dwm.suckless.org/) and [dlmayhem/terror-dwm](https://codeberg.org/dlmayhem/terror-dwm), identified in the original README. Patch ideas include pertag, systray, awesomebar, status2d, statusallmons, push and uselessgap. The integrated source is the build; the retained statusallmons diff is a reference, not an extra installation step.

The grayscale palette is inspired by [eyes.nvim](https://github.com/amedoeyes/eyes.nvim). Original MIT/X Consortium notices are in `mit-x-consortium.txt`; the inherited fork is GPL-3.0-or-later, reproduced in `LICENSE` and `gpl-v3.txt`.
