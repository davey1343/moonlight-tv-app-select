"""Draws simple, generic controller outline icons (white on transparent) for the Moonlight fork.
Original line drawings: not copies of any manufacturer's artwork."""
import math
import sys
import cairocffi as cairo

W, H = 144, 96
STROKE = 6.0


def body(ctx, grip_spread=1.0, top_flat=0.0):
    """Generic two-grip controller body, centred in the canvas."""
    cx = W / 2
    top = 18
    # outer top edge
    ctx.move_to(cx - 40 - top_flat, top)
    ctx.line_to(cx + 40 + top_flat, top)
    # right shoulder down into the right grip
    ctx.curve_to(cx + 58, top, cx + 64, top + 10, cx + 66, top + 26)
    ctx.curve_to(cx + 68 * grip_spread, top + 46, cx + 70 * grip_spread, top + 64, cx + 58 * grip_spread, top + 70)
    ctx.curve_to(cx + 48 * grip_spread, top + 75, cx + 40, top + 66, cx + 34, top + 54)
    # bottom centre
    ctx.curve_to(cx + 26, top + 44, cx - 26, top + 44, cx - 34, top + 54)
    # left grip
    ctx.curve_to(cx - 40, top + 66, cx - 48 * grip_spread, top + 75, cx - 58 * grip_spread, top + 70)
    ctx.curve_to(cx - 70 * grip_spread, top + 64, cx - 68 * grip_spread, top + 46, cx - 66, top + 26)
    ctx.curve_to(cx - 64, top + 10, cx - 58, top, cx - 40 - top_flat, top)
    ctx.close_path()
    ctx.stroke()


def circle(ctx, x, y, r):
    ctx.new_sub_path()
    ctx.arc(x, y, r, 0, 2 * math.pi)
    ctx.stroke()


def dot(ctx, x, y, r):
    ctx.new_sub_path()
    ctx.arc(x, y, r, 0, 2 * math.pi)
    ctx.fill()


def dpad(ctx, x, y, s):
    ctx.move_to(x - s, y)
    ctx.line_to(x + s, y)
    ctx.move_to(x, y - s)
    ctx.line_to(x, y + s)
    ctx.stroke()


def buttons(ctx, x, y, s, r=2.6):
    for dx, dy in ((0, -s), (s, 0), (0, s), (-s, 0)):
        dot(ctx, x + dx, y + dy, r)


def ps_style(ctx, touchpad_w, light_bar):
    """Symmetrical sticks low in the middle; d-pad and face buttons up top."""
    body(ctx, 1.0, 0)
    cx = W / 2
    # touchpad
    ctx.rectangle(cx - touchpad_w / 2, 22, touchpad_w, 16)
    ctx.stroke()
    if light_bar:
        ctx.move_to(cx - touchpad_w / 2 + 4, 44)
        ctx.line_to(cx + touchpad_w / 2 - 4, 44)
        ctx.stroke()
    dpad(ctx, cx - 44, 38, 7)
    buttons(ctx, cx + 44, 38, 8)
    circle(ctx, cx - 18, 52, 7)
    circle(ctx, cx + 18, 52, 7)


def xbox_style(ctx, one):
    """Offset sticks: left stick high, right stick low."""
    body(ctx, 1.03, 2)
    cx = W / 2
    circle(ctx, cx - 40, 36, 8)          # left stick, top
    dpad(ctx, cx - 18, 51, 6)            # d-pad, low
    circle(ctx, cx + 20, 51, 7)          # right stick, low
    buttons(ctx, cx + 42, 36, 8)
    if one:
        # small centre button for the "One" variant
        circle(ctx, cx, 30, 4)
    else:
        # share button between the menu buttons
        dot(ctx, cx, 40, 2.6)
        dot(ctx, cx - 9, 34, 2.2)
        dot(ctx, cx + 9, 34, 2.2)


def switch_style(ctx):
    """Two detachable halves side by side."""
    cx = W / 2
    for side in (-1, 1):
        x0 = cx + (4 if side > 0 else -30)
        ctx.new_sub_path()
        r = 12
        x, y, w, h = x0, 14, 26, 68
        if side < 0:
            ctx.move_to(x + w, y)
            ctx.line_to(x + r, y)
            ctx.arc_negative(x + r, y + r, r, -math.pi / 2, math.pi)
            ctx.line_to(x, y + h - r)
            ctx.arc_negative(x + r, y + h - r, r, math.pi, math.pi / 2)
            ctx.line_to(x + w, y + h)
        else:
            ctx.move_to(x, y)
            ctx.line_to(x + w - r, y)
            ctx.arc(x + w - r, y + r, r, -math.pi / 2, 0)
            ctx.line_to(x + w, y + h - r)
            ctx.arc(x + w - r, y + h - r, r, 0, math.pi / 2)
            ctx.line_to(x, y + h)
        ctx.close_path()
        ctx.stroke()
    circle(ctx, cx - 17, 32, 6)
    buttons(ctx, cx - 17, 58, 6, 2.2)
    buttons(ctx, cx + 17, 32, 6, 2.2)
    circle(ctx, cx + 17, 58, 6)


def render(name, fn):
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    ctx = cairo.Context(surf)
    ctx.set_source_rgba(1, 1, 1, 1)
    ctx.set_line_width(STROKE)
    ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    fn(ctx)
    surf.write_to_png(f"{sys.argv[1]}/pad_{name}.png")


render("ds5", lambda c: ps_style(c, 40, True))
render("ds4", lambda c: ps_style(c, 32, False))
render("xbox", lambda c: xbox_style(c, False))
render("xbox_one", lambda c: xbox_style(c, True))
render("switch", switch_style)
