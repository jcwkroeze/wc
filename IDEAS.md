# Ideas

## Infinite canvas for windows (2026-09-16)

Give labwc an infinite canvas: windows live on a boundless 2D plane instead of
fixed workspaces, and you pan the viewport around — e.g. hold mouse button 4
(side button) and drag — to arrange unlimited windows spatially.

Rough design notes (unverified against source):

1. Likely implemented as an offset applied to the workspace scene tree
   (normal views only); layer-shell surfaces (sfwbar, swaybg) stay fixed.
2. Trigger: a new interactive grab mode alongside labwc's existing
   move/resize grabs (hold button 8/9 + drag), possibly plus scroll-wheel
   bindings and keybind actions.
3. Open questions: new-window placement in the current viewport,
   maximize/fullscreen semantics, dual-monitor behavior, an action to jump
   back to origin or to a given window.

Status: idea only, not started.
