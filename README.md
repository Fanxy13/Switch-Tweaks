# Switch-Tweaks
A List of Tweaks I Coded with AI assistent for my Modded Switch Lite

## Tweaks

### [browser-unlock](browser-unlock/)
Brings back the Switch's built-in web browser on newer firmware (22 / 23).
On these versions the browser refuses to open with "This feature is not
available" whenever the console can't reach Nintendo's servers (90DNS, a DNS
blocker, a long time offline, or a ban). A tiny Atmosphère system module
answers the `ns:vm` safe-version / vulnerability check locally — for the web
applets only — so the browser opens again. Ships with **Ivy**, a small
homebrew app that opens the browser.

> Builds cleanly, but not yet tested on real hardware.
