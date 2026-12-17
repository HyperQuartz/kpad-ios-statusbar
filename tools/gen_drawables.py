#!/usr/bin/env python3
"""Generate iOS-style Wi-Fi vectors, transparent activity vectors, and Apple battery outlines."""

import math
import os


def arc_path(cx: float, cy: float, radius: float, thickness: float,
             deg_start: float = -135.0, deg_end: float = -45.0) -> str:
    r_in = radius - thickness / 2.0
    r_out = radius + thickness / 2.0
    r_cap = thickness / 2.0
    a0 = math.radians(deg_start)
    a1 = math.radians(deg_end)

    ox0, oy0 = cx + r_out * math.cos(a0), cy + r_out * math.sin(a0)
    ox1, oy1 = cx + r_out * math.cos(a1), cy + r_out * math.sin(a1)
    ix1, iy1 = cx + r_in * math.cos(a1), cy + r_in * math.sin(a1)
    ix0, iy0 = cx + r_in * math.cos(a0), cy + r_in * math.sin(a0)

    return (
        f"M{ox0:.3f},{oy0:.3f} "
        f"A{r_out:.3f},{r_out:.3f} 0 0,1 {ox1:.3f},{oy1:.3f} "
        f"A{r_cap:.3f},{r_cap:.3f} 0 0,1 {ix1:.3f},{iy1:.3f} "
        f"A{r_in:.3f},{r_in:.3f} 0 0,0 {ix0:.3f},{iy0:.3f} "
        f"A{r_cap:.3f},{r_cap:.3f} 0 0,1 {ox0:.3f},{oy0:.3f} Z"
    )


def dot_path(cx: float, cy: float, r: float) -> str:
    return (
        f"M{cx - r:.3f},{cy:.3f} "
        f"A{r:.3f},{r:.3f} 0 1,0 {cx + r:.3f},{cy:.3f} "
        f"A{r:.3f},{r:.3f} 0 1,0 {cx - r:.3f},{cy:.3f} Z"
    )


DOT_D = dot_path(10.0, 14.15, 1.48)
MID_D = arc_path(10.0, 14.50, 5.15, 1.82)
OUT_D = arc_path(10.0, 14.50, 8.95, 1.82)

HOLLOW_BODY_D = (
    "M5.5,4.2 H19.9 A3.5,3.5 0 0,1 23.4,7.7 V12.3 A3.5,3.5 0 0,1 19.9,15.8 "
    "H5.5 A3.5,3.5 0 0,1 2.0,12.3 V7.7 A3.5,3.5 0 0,1 5.5,4.2 Z"
)

HOLLOW_CAP_D = "M24.2,7.8 A1.55,2.2 0 0,1 24.2,12.2 Z"

HOLLOW_BOLT_D = (
    "M4.55,5.05 C4.67,5.05 4.74,5.17 4.69,5.28 L3.72,9.30 H5.48 "
    "C5.75,9.30 5.90,9.58 5.73,9.80 L2.32,14.88 C2.22,15.01 2.01,14.91 2.06,14.75 "
    "L3.06,10.70 H1.48 C1.21,10.70 1.07,10.42 1.24,10.20 L4.40,5.12 "
    "C4.44,5.07 4.49,5.05 4.55,5.05 Z"
)


def moon_path(cx1: float = 8.0, cy1: float = 10.0, r1: float = 5.4,
              cx2: float = 10.2, cy2: float = 8.2, r2: float = 4.6) -> str:
    """Exact intersection crescent of outer circle C1 minus upper-right cutout C2."""
    dx, dy = cx2 - cx1, cy2 - cy1
    d = math.hypot(dx, dy)
    a = (r1 * r1 - r2 * r2 + d * d) / (2.0 * d)
    h = math.sqrt(max(0.0, r1 * r1 - a * a))
    xm = cx1 + a * dx / d
    ym = cy1 + a * dy / d
    rx = -dy * (h / d)
    ry = dx * (h / d)
    p1 = (xm + rx, ym + ry)  # top-ish intersection
    p2 = (xm - rx, ym - ry)  # right/bottom-ish intersection
    # Ensure p1 is upper-left intersection and p2 is lower-right intersection
    if p1[1] > p2[1]:
        p1, p2 = p2, p1
    # Outer arc from p1 counter-clockwise (sweep=0) around bottom-left to p2 (large arc = 1),
    # then inner arc from p2 back to p1 around C2 (sweep=1, large arc = 0).
    return (
        f"M{p1[0]:.3f},{p1[1]:.3f} "
        f"A{r1:.3f},{r1:.3f} 0 1,0 {p2[0]:.3f},{p2[1]:.3f} "
        f"A{r2:.3f},{r2:.3f} 0 0,1 {p1[0]:.3f},{p1[1]:.3f} Z"
    )


MOON_D = moon_path()

LOCATION_D = (
    "M13.38,4.78 C13.52,4.72 13.65,4.85 13.59,4.99 "
    "L9.28,15.18 C9.20,15.37 8.92,15.34 8.88,15.14 "
    "L8.14,11.12 C8.12,11.00 8.02,10.90 7.90,10.88 "
    "L3.88,10.14 C3.68,10.10 3.65,9.82 3.84,9.74 Z"
)

AIRPLANE_D = (
    "M15.45,10.00 C15.45,10.52 14.88,10.86 13.95,10.86 "
    "H10.65 L6.75,15.45 C6.64,15.58 6.46,15.62 6.30,15.56 "
    "L5.68,15.34 C5.50,15.27 5.42,15.07 5.50,14.90 L7.65,10.86 "
    "H4.62 L3.25,12.55 C3.17,12.65 3.04,12.69 2.91,12.65 "
    "L2.38,12.48 C2.23,12.43 2.16,12.26 2.24,12.12 L3.38,10.00 "
    "L2.24,7.88 C2.16,7.74 2.23,7.57 2.38,7.52 "
    "L2.91,7.35 C3.04,7.31 3.17,7.35 3.25,7.45 L4.62,9.14 "
    "H7.65 L5.50,5.10 C5.42,4.93 5.50,4.73 5.68,4.66 "
    "L6.30,4.44 C6.46,4.38 6.64,4.42 6.75,4.55 L10.65,9.14 "
    "H13.95 C14.88,9.14 15.45,9.48 15.45,10.00 Z"
)

ALARM_D = (
    # Left ear bell
    "M3.35,6.65 A2.05,2.05 0 0,1 6.35,4.35 A5.60,5.60 0 0,0 3.35,6.65 Z "
    # Right ear bell
    "M14.65,6.65 A5.60,5.60 0 0,0 11.65,4.35 A2.05,2.05 0 0,1 14.65,6.65 Z "
    # Clock body (cx=9.0, cy=10.5, r=4.8)
    "M9.00,5.70 A4.80,4.80 0 1,0 9.00,15.30 A4.80,4.80 0 1,0 9.00,5.70 Z "
    # Cutout hands (evenOdd)
    "M8.45,7.45 C8.45,7.15 8.70,6.90 9.00,6.90 C9.30,6.90 9.55,7.15 9.55,7.45 "
    "V10.18 L11.40,11.25 C11.66,11.40 11.75,11.74 11.60,12.00 "
    "C11.45,12.26 11.11,12.35 10.85,12.20 L8.72,10.97 "
    "C8.55,10.87 8.45,10.69 8.45,10.50 Z"
)

BELL_SLASH_D = (
    # Slash bar
    "M3.10,4.45 C3.32,4.23 3.68,4.23 3.90,4.45 L14.15,14.70 "
    "C14.37,14.92 14.37,15.28 14.15,15.50 C13.93,15.72 13.57,15.72 13.35,15.50 "
    "L3.10,5.25 C2.88,5.03 2.88,4.67 3.10,4.45 Z "
    # Top/right bell above slash
    "M8.50,4.25 C10.48,4.25 12.08,5.80 12.18,7.78 L12.32,10.22 "
    "C12.36,10.92 12.66,11.58 13.15,12.06 L6.08,4.99 "
    "C6.77,4.52 7.60,4.25 8.50,4.25 Z "
    # Lower/left bell below slash
    "M4.75,7.55 L11.02,13.82 H3.82 C3.15,13.82 2.84,13.00 3.34,12.54 "
    "L3.70,12.20 C4.32,11.62 4.68,10.82 4.72,9.97 Z "
    # Clapper bottom
    "M6.95,14.50 H10.05 C9.85,15.32 9.24,15.85 8.50,15.85 "
    "C7.76,15.85 7.15,15.32 6.95,14.50 Z"
)

BAT_FRAME_D = (
    "M17.982,4.116C19.958,4.116 20.946,4.115 21.71,4.477C22.498,4.85 23.132,5.484 "
    "23.504,6.272C23.689,6.663 23.778,7.113 23.821,7.725C23.829,7.836 23.937,7.914 "
    "24.048,7.909C24.07,7.908 24.096,7.908 24.148,7.908C24.199,7.908 24.225,7.908 "
    "24.247,7.909C24.769,7.931 25.189,8.35 25.211,8.873C25.212,8.894 25.212,8.921 "
    "25.212,8.972V11.027C25.212,11.078 25.212,11.105 25.211,11.127C25.189,11.649 "
    "24.769,12.068 24.247,12.09C24.225,12.091 24.199,12.091 24.148,12.091C24.096,12.091 "
    "24.07,12.091 24.048,12.09C23.937,12.085 23.829,12.162 23.821,12.274C23.778,12.886 "
    "23.69,13.337 23.504,13.729C23.132,14.516 22.498,15.151 21.71,15.523C20.946,15.884 "
    "19.958,15.884 17.982,15.884H8.485C6.509,15.884 5.521,15.884 4.756,15.523C3.969,15.151 "
    "3.334,14.517 2.961,13.729C2.6,12.965 2.6,11.976 2.6,10C2.6,8.025 2.6,7.036 "
    "2.961,6.272C3.334,5.484 3.969,4.85 4.756,4.477C5.521,4.116 6.509,4.116 8.485,4.116"
    "H17.982ZM8.485,5.141C7.481,5.141 6.786,5.142 6.245,5.183C5.715,5.224 5.417,5.299 "
    "5.195,5.404C4.622,5.675 4.159,6.137 3.888,6.71C3.783,6.932 3.708,7.23 3.667,7.76"
    "C3.626,8.301 3.625,8.997 3.625,10C3.625,11.004 3.626,11.7 3.667,12.241C3.708,12.771 "
    "3.783,13.069 3.888,13.29C4.159,13.864 4.622,14.325 5.195,14.596C5.417,14.701 "
    "5.715,14.776 6.245,14.817C6.786,14.858 7.481,14.859 8.485,14.859H17.982C18.986,14.859 "
    "19.681,14.858 20.222,14.817C20.752,14.776 21.05,14.701 21.272,14.596C21.845,14.325 "
    "22.306,13.864 22.578,13.29C22.683,13.069 22.758,12.771 22.798,12.241C22.84,11.7 "
    "22.84,11.004 22.84,10C22.84,8.997 22.84,8.301 22.798,7.76C22.758,7.23 22.682,6.932 "
    "22.578,6.71C22.306,6.137 21.845,5.675 21.272,5.404C21.05,5.299 20.752,5.224 "
    "20.222,5.183C19.681,5.142 18.986,5.141 17.982,5.141H8.485Z"
)

BAT_BOLT_D = (
    "M15.142,4.111C15.265,4.111 15.354,4.229 15.321,4.347L14.003,9.066L15.74,9.066"
    "C16.087,9.066 16.26,9.066 16.351,9.137C16.431,9.199 16.478,9.294 16.48,9.395"
    "C16.482,9.511 16.378,9.649 16.171,9.926L11.749,15.821C11.717,15.864 11.667,15.889 "
    "11.614,15.889C11.503,15.889 11.422,15.782 11.452,15.675L12.785,10.935H10.762"
    "C10.406,10.935 10.227,10.935 10.136,10.862C10.056,10.798 10.009,10.702 10.009,10.6"
    "C10.009,10.482 10.119,10.342 10.34,10.063L14.996,4.182C15.031,4.137 15.085,4.111 "
    "15.142,4.111Z"
)

BAT_FRAME_CHARGE_D = (
    "M13.53,4.115H8.485H8.484C6.509,4.115 5.521,4.115 4.756,4.477C3.969,4.849 "
    "3.334,5.484 2.961,6.271C2.6,7.036 2.6,8.024 2.6,9.999V10V10.004C2.6,11.977 "
    "2.6,12.965 2.961,13.729C3.334,14.516 3.969,15.15 4.756,15.523C5.521,15.884 "
    "6.509,15.884 8.484,15.884H8.485H10.156L10.444,14.858H8.485C7.481,14.858 "
    "6.786,14.858 6.245,14.816C5.715,14.776 5.417,14.7 5.195,14.596C4.622,14.325 "
    "4.159,13.863 3.888,13.29C3.783,13.068 3.708,12.77 3.667,12.24C3.626,11.699 "
    "3.625,11.004 3.625,10C3.625,8.996 3.626,8.301 3.667,7.76C3.708,7.23 3.783,6.932 "
    "3.888,6.71C4.159,6.137 4.622,5.674 5.195,5.403C5.417,5.299 5.715,5.223 "
    "6.245,5.183C6.786,5.141 7.481,5.141 8.485,5.141H12.723L13.53,4.115ZM14.005,14.858"
    "H17.982C18.986,14.858 19.681,14.858 20.222,14.816C20.752,14.776 21.05,14.701 "
    "21.272,14.596C21.845,14.325 22.306,13.863 22.578,13.29C22.683,13.068 22.758,12.77 "
    "22.798,12.24C22.84,11.699 22.84,11.004 22.84,10C22.84,8.996 22.84,8.301 "
    "22.798,7.76C22.758,7.23 22.682,6.932 22.578,6.71C22.306,6.137 21.845,5.674 "
    "21.272,5.403C21.05,5.298 20.752,5.223 20.222,5.183C19.681,5.141 18.986,5.141 "
    "17.982,5.141H16.377L16.663,4.115H17.982H17.986C19.959,4.115 20.947,4.115 "
    "21.71,4.477C22.498,4.849 23.132,5.484 23.504,6.271C23.689,6.663 23.778,7.113 "
    "23.821,7.724C23.829,7.836 23.937,7.913 24.048,7.908C24.07,7.907 24.096,7.907 "
    "24.148,7.907C24.199,7.907 24.225,7.907 24.247,7.908C24.769,7.931 25.189,8.349 "
    "25.211,8.872C25.212,8.894 25.212,8.92 25.212,8.972V11.026C25.212,11.078 "
    "25.212,11.104 25.211,11.126C25.189,11.649 24.769,12.067 24.247,12.09C24.225,12.091 "
    "24.199,12.091 24.148,12.091C24.096,12.091 24.07,12.091 24.048,12.09C23.937,12.085 "
    "23.829,12.162 23.821,12.273C23.778,12.886 23.69,13.337 23.504,13.729C23.132,14.516 "
    "22.498,15.15 21.71,15.523C20.947,15.884 19.959,15.884 17.986,15.884H17.982H13.235"
    "L14.005,14.858Z"
)


def write_wifi_vector(out_path: str, color: str, alphas: tuple[float, float, float]) -> None:
    a_dot, a_mid, a_out = alphas
    xml = (
        '<vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
        '    android:width="20dp"\n'
        '    android:height="20dp"\n'
        '    android:viewportWidth="20"\n'
        '    android:viewportHeight="20">\n'
        f'    <path android:fillColor="{color}" android:fillAlpha="{a_dot:.2f}" android:pathData="{DOT_D}" />\n'
        f'    <path android:fillColor="{color}" android:fillAlpha="{a_mid:.2f}" android:pathData="{MID_D}" />\n'
        f'    <path android:fillColor="{color}" android:fillAlpha="{a_out:.2f}" android:pathData="{OUT_D}" />\n'
        '</vector>\n'
    )
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(xml)


def write_empty_vector(out_path: str) -> None:
    xml = (
        '<vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
        '    android:width="0.1dp"\n'
        '    android:height="20dp"\n'
        '    android:viewportWidth="1"\n'
        '    android:viewportHeight="20" />\n'
    )
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(xml)


def write_battery_bg(out_path: str, color: str, charging: bool) -> None:
    if charging:
        paths = (
            f'    <path android:fillColor="{color}" android:fillAlpha="1.0" android:pathData="{BAT_BOLT_D}" />\n'
            f'    <path android:fillColor="{color}" android:fillAlpha="0.45" android:fillType="evenOdd" android:pathData="{BAT_FRAME_CHARGE_D}" />\n'
        )
    else:
        paths = (
            f'    <path android:fillColor="{color}" android:fillAlpha="0.45" android:pathData="{BAT_FRAME_D}" />\n'
        )
    xml = (
        '<vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
        '    android:width="28dp"\n'
        '    android:height="20dp"\n'
        '    android:viewportWidth="28"\n'
        '    android:viewportHeight="20">\n'
        f'{paths}'
        '</vector>\n'
    )
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(xml)


def write_hollow_normal(out_path: str, color: str) -> None:
    xml = (
        '<vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
        '    android:width="28dp"\n'
        '    android:height="20dp"\n'
        '    android:viewportWidth="28"\n'
        '    android:viewportHeight="20">\n'
        f'    <path android:fillColor="{color}" android:fillAlpha="0.38" android:pathData="{HOLLOW_BODY_D}" />\n'
        f'    <path android:fillColor="{color}" android:fillAlpha="0.44" android:pathData="{HOLLOW_CAP_D}" />\n'
        '</vector>\n'
    )
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(xml)


def write_hollow_progress(out_path: str, color: str) -> None:
    xml = (
        '<vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
        '    android:width="28dp"\n'
        '    android:height="20dp"\n'
        '    android:viewportWidth="28"\n'
        '    android:viewportHeight="20">\n'
        f'    <path android:fillColor="{color}" android:fillAlpha="1.0" android:pathData="{HOLLOW_BODY_D}" />\n'
        '</vector>\n'
    )
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(xml)


def write_hollow_bolt(out_path: str, color: str) -> None:
    xml = (
        '<vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
        '    android:width="7dp"\n'
        '    android:height="20dp"\n'
        '    android:viewportWidth="7"\n'
        '    android:viewportHeight="20">\n'
        f'    <path android:fillColor="{color}" android:fillAlpha="1.0" android:pathData="{HOLLOW_BOLT_D}" />\n'
        '</vector>\n'
    )
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(xml)


def write_vector(out_path: str, w: int, h: int, body: str) -> None:
    xml = (
        '<vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
        f'    android:width="{w}dp"\n'
        f'    android:height="{h}dp"\n'
        f'    android:viewportWidth="{w}"\n'
        f'    android:viewportHeight="{h}">\n'
        f'{body}'
        '</vector>\n'
    )
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(xml)


def write_vpn_badge(out_path: str, color: str) -> None:
    body = (
        f'    <path android:strokeColor="{color}" android:strokeWidth="1.3" '
        'android:fillColor="#00000000" '
        'android:pathData="M4.3,5.0 H20.7 A2.5,2.5 0 0,1 23.2,7.5 V12.5 A2.5,2.5 0 0,1 20.7,15.0 H4.3 A2.5,2.5 0 0,1 1.8,12.5 V7.5 A2.5,2.5 0 0,1 4.3,5.0 Z" />\n'
        # V
        f'    <path android:strokeColor="{color}" android:strokeWidth="1.2" '
        'android:strokeLineCap="round" android:strokeLineJoin="round" android:fillColor="#00000000" '
        'android:pathData="M5.1,7.8 L6.85,12.2 L8.6,7.8" />\n'
        # P
        f'    <path android:strokeColor="{color}" android:strokeWidth="1.2" '
        'android:strokeLineCap="round" android:strokeLineJoin="round" android:fillColor="#00000000" '
        'android:pathData="M10.7,12.2 V7.8 H12.45 A1.25,1.25 0 0,1 12.45,10.3 H10.7" />\n'
        # N
        f'    <path android:strokeColor="{color}" android:strokeWidth="1.2" '
        'android:strokeLineCap="round" android:strokeLineJoin="round" android:fillColor="#00000000" '
        'android:pathData="M15.9,12.2 V7.8 L19.1,12.2 V7.8" />\n'
    )
    write_vector(out_path, 25, 20, body)


def write_hotspot_links(out_path: str, color: str) -> None:
    body = (
        # Left link (open slightly at right-top/bottom crossover)
        f'    <path android:strokeColor="{color}" android:strokeWidth="1.65" '
        'android:strokeLineCap="round" android:fillColor="#00000000" '
        'android:pathData="M10.6,7.4 A3.2,3.2 0 0,0 6.4,6.8 H6.0 A3.2,3.2 0 0,0 6.0,13.2 H6.4 A3.2,3.2 0 0,0 9.6,10.0" />\n'
        # Right link
        f'    <path android:strokeColor="{color}" android:strokeWidth="1.65" '
        'android:strokeLineCap="round" android:fillColor="#00000000" '
        'android:pathData="M11.4,12.6 A3.2,3.2 0 0,0 15.6,13.2 H16.0 A3.2,3.2 0 0,0 16.0,6.8 H15.6 A3.2,3.2 0 0,0 12.4,10.0" />\n'
    )
    write_vector(out_path, 22, 20, body)


def write_headphones(out_path: str, color: str) -> None:
    body = (
        f'    <path android:strokeColor="{color}" android:strokeWidth="1.55" '
        'android:strokeLineCap="round" android:fillColor="#00000000" '
        'android:pathData="M3.8,11.6 V10.2 A5.2,5.2 0 0,1 14.2,10.2 V11.6" />\n'
        f'    <path android:fillColor="{color}" '
        'android:pathData="M3.1,10.4 H4.6 A1.3,1.3 0 0,1 5.9,11.7 V14.1 A1.3,1.3 0 0,1 4.6,15.4 H3.9 A1.6,1.6 0 0,1 2.3,13.8 V11.2 A0.8,0.8 0 0,1 3.1,10.4 Z" />\n'
        f'    <path android:fillColor="{color}" '
        'android:pathData="M13.4,10.4 H14.9 A0.8,0.8 0 0,1 15.7,11.2 V13.8 A1.6,1.6 0 0,1 14.1,15.4 H13.4 A1.3,1.3 0 0,1 12.1,14.1 V11.7 A1.3,1.3 0 0,1 13.4,10.4 Z" />\n'
    )
    write_vector(out_path, 18, 20, body)


def write_airplay(out_path: str, color: str) -> None:
    body = (
        f'    <path android:strokeColor="{color}" android:strokeWidth="1.45" '
        'android:strokeLineCap="round" android:strokeLineJoin="round" android:fillColor="#00000000" '
        'android:pathData="M5.6,13.1 H4.1 A1.5,1.5 0 0,1 2.6,11.6 V6.3 A1.5,1.5 0 0,1 4.1,4.8 H13.9 A1.5,1.5 0 0,1 15.4,6.3 V11.6 A1.5,1.5 0 0,1 13.9,13.1 H12.4" />\n'
        f'    <path android:fillColor="{color}" '
        'android:pathData="M9.0,11.3 L12.0,15.3 H6.0 Z" />\n'
    )
    write_vector(out_path, 18, 20, body)


def main() -> None:
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out_dir = os.path.join(root, "overlay", "res", "drawable")
    os.makedirs(out_dir, exist_ok=True)

    count = 0
    for base in ("stat_sys_wifi_in", "stat_sys_wifi_out", "stat_sys_wifi_inout"):
        for suffix in ("", "_darkmode", "_tint"):
            write_empty_vector(os.path.join(out_dir, f"{base}{suffix}.xml"))
            count += 1

    level_alphas = {
        0: (0.30, 0.30, 0.30),
        1: (1.00, 0.30, 0.30),
        2: (1.00, 1.00, 0.30),
        3: (1.00, 1.00, 1.00),
    }
    colors = {
        "": "#ffffffff",
        "_darkmode": "#ff000000",
        "_tint": "#ff000000",
    }

    for prefix in ("stat_sys_wifi_signal", "stat_sys_slave_wifi_signal", "stat_sys_wifi_signal_unavailable"):
        unavail = "unavailable" in prefix
        for lvl in range(4):
            alphas = (0.35, 0.35, 0.35) if unavail else level_alphas[lvl]
            for suffix, color in colors.items():
                name = f"{prefix}_{lvl}{suffix}.xml"
                write_wifi_vector(os.path.join(out_dir, name), color, alphas)
                count += 1

    bat_colors = {
        "": "#ffffffff",
        "_dark": "#ff000000",
        "_tint": "#ff000000",
    }
    for suffix, color in bat_colors.items():
        write_battery_bg(os.path.join(out_dir, f"battery_meter_bg{suffix}.xml"), color, False)
        write_battery_bg(os.path.join(out_dir, f"battery_meter_bg_charge{suffix}.xml"), color, True)
        write_battery_bg(os.path.join(out_dir, f"battery_meter_bg_quick_charge{suffix}.xml"), color, True)
        count += 3

    # Hollow (inside-battery) normal backgrounds + progress + radius + charging bolt
    for suffix, color in bat_colors.items():
        write_hollow_normal(os.path.join(out_dir, f"hollow_battery_meter_normal{suffix}.xml"), color)
        write_hollow_progress(os.path.join(out_dir, f"hollow_battery_meter_progress_normal{suffix}.xml"), color)
        write_hollow_bolt(os.path.join(out_dir, f"hollow_battery_meter_charging{suffix}.xml"), color)
        write_hollow_bolt(os.path.join(out_dir, f"hollow_battery_meter_quick_charging{suffix}.xml"), color)
        count += 4

    write_hollow_progress(os.path.join(out_dir, "hollow_battery_meter_progress_charging.xml"), "#ff34c759")
    write_hollow_progress(os.path.join(out_dir, "hollow_battery_meter_progress_low.xml"), "#ffff3b30")
    write_hollow_progress(os.path.join(out_dir, "hollow_battery_meter_progress_power_save.xml"), "#ffffcc00")
    write_hollow_progress(os.path.join(out_dir, "hollow_battery_meter_radius.xml"), "#ffffffff")
    count += 4

    # Apple SF Symbols system status bar icons (all aligned to 20dp height & y=10.0 centerline)
    sys_colors = {
        "": "#ffffffff",
        "_darkmode": "#ff000000",
        "_tint": "#ff000000",
    }

    for suffix, color in sys_colors.items():
        # VPN
        write_vpn_badge(os.path.join(out_dir, f"stat_sys_vpn{suffix}.xml"), color)
        # Do Not Disturb / Quiet mode
        write_vector(
            os.path.join(out_dir, f"stat_sys_quiet_mode{suffix}.xml"), 16, 20,
            f'    <path android:fillColor="{color}" android:pathData="{MOON_D}" />\n',
        )
        # Location / GPS
        write_vector(
            os.path.join(out_dir, f"stat_sys_gps_on{suffix}.xml"), 16, 20,
            f'    <path android:fillColor="{color}" android:pathData="{LOCATION_D}" />\n',
        )
        # Airplane mode (MIUI signal flightmode)
        write_vector(
            os.path.join(out_dir, f"stat_sys_signal_flightmode{suffix}.xml"), 18, 20,
            f'    <path android:fillColor="{color}" android:pathData="{AIRPLANE_D}" />\n',
        )
        # Hotspot signals 0..3
        for lvl in range(4):
            write_hotspot_links(os.path.join(out_dir, f"stat_sys_hotspot_signal_{lvl}{suffix}.xml"), color)
        # Headphones
        write_headphones(os.path.join(out_dir, f"stat_sys_wireless_headset{suffix}.xml"), color)
        write_headphones(os.path.join(out_dir, f"stat_sys_headset{suffix}.xml"), color)
        write_headphones(os.path.join(out_dir, f"stat_sys_headset_without_mic{suffix}.xml"), color)
        # Alarm & dim alarm
        write_vector(
            os.path.join(out_dir, f"stat_sys_alarm{suffix}.xml"), 18, 20,
            f'    <path android:fillColor="{color}" android:fillType="evenOdd" android:pathData="{ALARM_D}" />\n',
        )
        write_vector(
            os.path.join(out_dir, f"stat_sys_alarm_dim{suffix}.xml"), 18, 20,
            f'    <path android:fillColor="{color}" android:fillAlpha="0.45" android:fillType="evenOdd" android:pathData="{ALARM_D}" />\n',
        )
        # Silent / Mute
        write_vector(
            os.path.join(out_dir, f"stat_sys_ringer_silent{suffix}.xml"), 17, 20,
            f'    <path android:fillColor="{color}" android:pathData="{BELL_SLASH_D}" />\n',
        )
        count += 13

    # Single-variant / AOSP names (white; tinted by SystemUI when needed)
    write_vpn_badge(os.path.join(out_dir, "stat_sys_vpn_ic.xml"), "#ffffffff")
    write_vpn_badge(os.path.join(out_dir, "stat_sys_branded_vpn.xml"), "#ffffffff")
    write_vector(
        os.path.join(out_dir, "stat_sys_dnd.xml"), 16, 20,
        f'    <path android:fillColor="#ffffffff" android:pathData="{MOON_D}" />\n',
    )
    write_vector(
        os.path.join(out_dir, "stat_sys_airplane_mode.xml"), 18, 20,
        f'    <path android:fillColor="#ffffffff" android:pathData="{AIRPLANE_D}" />\n',
    )
    write_hotspot_links(os.path.join(out_dir, "stat_sys_hotspot.xml"), "#ffffffff")
    write_airplay(os.path.join(out_dir, "stat_sys_cast.xml"), "#ffffffff")
    # Apple SF Symbols privacy icons (video.fill & mic.fill)
    write_vector(
        os.path.join(out_dir, "status_bar_privacy_camera.xml"), 13, 12,
        '    <path android:fillColor="#ffffffff" android:pathData="M2.1,2.4 H7.3 A1.3,1.3 0 0,1 8.6,3.7 V8.3 A1.3,1.3 0 0,1 7.3,9.6 H2.1 A1.3,1.3 0 0,1 0.8,8.3 V3.7 A1.3,1.3 0 0,1 2.1,2.4 Z M9.4,4.45 L11.55,3.1 A0.5,0.5 0 0,1 12.3,3.53 V8.47 A0.5,0.5 0 0,1 11.55,8.9 L9.4,7.55 Z" />\n',
    )
    write_vector(
        os.path.join(out_dir, "status_bar_privacy_micphone.xml"), 11, 13,
        '    <path android:fillColor="#ffffffff" android:pathData="M5.5,1.2 A1.85,1.85 0 0,1 7.35,3.05 V6.15 A1.85,1.85 0 0,1 3.65,6.15 V3.05 A1.85,1.85 0 0,1 5.5,1.2 Z" />\n'
        '    <path android:strokeColor="#ffffffff" android:strokeWidth="1.2" android:strokeLineCap="round" android:fillColor="#00000000" android:pathData="M2.45,6.1 A3.05,3.05 0 0,0 8.55,6.1 M5.5,9.15 V11.2 M3.85,11.2 H7.15" />\n',
    )
    count += 8

    # =========================================================================
    # Control Center & QS SF Symbols (v2.5.0)
    # =========================================================================
    cc_out_dir = os.path.join(root, "overlay_cc", "res", "drawable")
    os.makedirs(cc_out_dir, exist_ok=True)
    night_out_dir = os.path.join(root, "overlay", "res", "drawable-night")
    os.makedirs(night_out_dir, exist_ok=True)

    def xform(paths_xml: str, dst_vp: float, visual_size: float,
              cx: float | None = None, cy: float | None = None) -> str:
        s = visual_size / 20.0
        tx = (dst_vp / 2.0 if cx is None else cx) - 12.0 * s
        ty = (dst_vp / 2.0 if cy is None else cy) - 12.0 * s
        return (
            f'    <group android:translateX="{tx:.3f}" android:translateY="{ty:.3f}" '
            f'android:scaleX="{s:.4f}" android:scaleY="{s:.4f}">\n'
            f'{paths_xml}'
            f'    </group>\n'
        )

    def write_avd(out_path: str, w_str: str, h_str: str, vp_w: int, vp_h: int,
                  inner_body: str) -> None:
        px = vp_w / 2.0
        py = vp_h / 2.0
        xml = (
            '<animated-vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
            '    xmlns:aapt="http://schemas.android.com/aapt">\n'
            '    <aapt:attr name="android:drawable">\n'
            '        <vector\n'
            f'            android:width="{w_str}"\n'
            f'            android:height="{h_str}"\n'
            f'            android:viewportWidth="{vp_w}"\n'
            f'            android:viewportHeight="{vp_h}">\n'
            f'            <group android:name="icon_root" android:pivotX="{px:.1f}" android:pivotY="{py:.1f}">\n'
            f'{inner_body}'
            '            </group>\n'
            '        </vector>\n'
            '    </aapt:attr>\n'
            '    <target android:name="icon_root">\n'
            '        <aapt:attr name="android:animation">\n'
            '            <set>\n'
            '                <objectAnimator\n'
            '                    android:duration="160"\n'
            '                    android:propertyName="scaleX"\n'
            '                    android:valueFrom="0.90"\n'
            '                    android:valueTo="1.0"\n'
            '                    android:valueType="floatType" />\n'
            '                <objectAnimator\n'
            '                    android:duration="160"\n'
            '                    android:propertyName="scaleY"\n'
            '                    android:valueFrom="0.90"\n'
            '                    android:valueTo="1.0"\n'
            '                    android:valueType="floatType" />\n'
            '            </set>\n'
            '        </aapt:attr>\n'
            '    </target>\n'
            '</animated-vector>\n'
        )
        with open(out_path, "w", encoding="utf-8", newline="\n") as f:
            f.write(xml)

    def write_vec_str(out_path: str, w_str: str, h_str: str, vp_w: int, vp_h: int,
                      body: str) -> None:
        xml = (
            '<vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
            f'    android:width="{w_str}"\n'
            f'    android:height="{h_str}"\n'
            f'    android:viewportWidth="{vp_w}"\n'
            f'    android:viewportHeight="{vp_h}">\n'
            f'{body}'
            '</vector>\n'
        )
        with open(out_path, "w", encoding="utf-8", newline="\n") as f:
            f.write(xml)

    def stroke_arc(cx: float, cy: float, r: float, deg0: float, deg1: float,
                   sw: float, color: str) -> str:
        a0, a1 = math.radians(deg0), math.radians(deg1)
        x0, y0 = cx + r * math.cos(a0), cy + r * math.sin(a0)
        x1, y1 = cx + r * math.cos(a1), cy + r * math.sin(a1)
        large = 1 if abs(deg1 - deg0) > 180 else 0
        sweep = 1 if deg1 > deg0 else 0
        return (
            f'        <path android:strokeColor="{color}" android:strokeWidth="{sw}" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" '
            f'android:pathData="M{x0:.3f},{y0:.3f} A{r:.3f},{r:.3f} 0 {large},{sweep} {x1:.3f},{y1:.3f}" />\n'
        )

    # ---- Canonical 24x24 SF Symbols Builders ----
    def sf_sun(c: str) -> str:
        rays = []
        for k in range(8):
            ang = math.radians(k * 45.0)
            x0, y0 = 12.0 + 6.9 * math.cos(ang), 12.0 + 6.9 * math.sin(ang)
            x1, y1 = 12.0 + 9.5 * math.cos(ang), 12.0 + 9.5 * math.sin(ang)
            rays.append(f"M{x0:.3f},{y0:.3f} L{x1:.3f},{y1:.3f}")
        return (
            f'        <path android:fillColor="{c}" android:pathData="{dot_path(12.0, 12.0, 4.45)}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="2.15" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" '
            f'android:pathData="{" ".join(rays)}" />\n'
        )

    def sf_speaker(c: str, muted: bool = False) -> str:
        horn = (
            "M3.0,9.4 H5.8 L10.2,5.6 C10.85,5.05 11.8,5.5 11.8,6.35 V17.65 "
            "C11.8,18.5 10.85,18.95 10.2,18.4 L5.8,14.6 H3.0 "
            "C2.35,14.6 1.9,14.15 1.9,13.5 V10.5 C1.9,9.85 2.35,9.4 3.0,9.4 Z"
        )
        if muted:
            return (
                f'        <path android:fillColor="{c}" android:pathData="{horn}" />\n'
                f'        <path android:strokeColor="{c}" android:strokeWidth="2.0" '
                f'android:strokeLineCap="round" android:fillColor="#00000000" '
                f'android:pathData="M15.2,9.2 L20.8,14.8 M20.8,9.2 L15.2,14.8" />\n'
            )
        return (
            f'        <path android:fillColor="{c}" android:pathData="{horn}" />\n'
            + stroke_arc(11.6, 12.0, 3.6, -38, 38, 1.65, c)
            + stroke_arc(11.6, 12.0, 6.2, -40, 40, 1.65, c)
            + stroke_arc(11.6, 12.0, 8.8, -42, 42, 1.65, c)
        )

    def sf_forward(c: str) -> str:
        d = (
            "M2.8,7.25 C2.8,6.35 3.8,5.8 4.55,6.28 L11.55,10.75 "
            "C12.22,11.18 12.22,12.18 11.55,12.61 L4.55,17.08 "
            "C3.8,17.56 2.8,17.01 2.8,16.11 Z "
            "M12.2,7.25 C12.2,6.35 13.2,5.8 13.95,6.28 L20.95,10.75 "
            "C21.62,11.18 21.62,12.18 20.95,12.61 L13.95,17.08 "
            "C13.2,17.56 12.2,17.01 12.2,16.11 Z"
        )
        return f'        <path android:fillColor="{c}" android:pathData="{d}" />\n'

    def sf_backward(c: str) -> str:
        d = (
            "M21.2,7.25 C21.2,6.35 20.2,5.8 19.45,6.28 L12.45,10.75 "
            "C11.78,11.18 11.78,12.18 12.45,12.61 L19.45,17.08 "
            "C20.2,17.56 21.2,17.01 21.2,16.11 Z "
            "M11.8,7.25 C11.8,6.35 10.8,5.8 10.05,6.28 L3.05,10.75 "
            "C2.38,11.18 2.38,12.18 3.05,12.61 L10.05,17.08 "
            "C10.8,17.56 11.8,17.01 11.8,16.11 Z"
        )
        return f'        <path android:fillColor="{c}" android:pathData="{d}" />\n'

    def sf_play_d() -> str:
        return (
            "M6.5,5.3 C6.5,4.15 7.78,3.45 8.75,4.07 L19.1,10.77 "
            "C19.98,11.34 19.98,12.66 19.1,13.23 L8.75,19.93 "
            "C7.78,20.55 6.5,19.85 6.5,18.7 Z"
        )

    def sf_pause_d() -> str:
        return (
            "M7.1,4.8 H9.1 A1.4,1.4 0 0,1 10.5,6.2 V17.8 A1.4,1.4 0 0,1 9.1,19.2 "
            "H7.1 A1.4,1.4 0 0,1 5.7,17.8 V6.2 A1.4,1.4 0 0,1 7.1,4.8 Z "
            "M14.9,4.8 H16.9 A1.4,1.4 0 0,1 18.3,6.2 V17.8 A1.4,1.4 0 0,1 16.9,19.2 "
            "H14.9 A1.4,1.4 0 0,1 13.5,17.8 V6.2 A1.4,1.4 0 0,1 14.9,4.8 Z"
        )

    def sf_airplay(c: str) -> str:
        tri = (
            "M11.15,13.25 C11.55,12.7 12.45,12.7 12.85,13.25 L16.7,18.4 "
            "C17.15,19.0 16.72,19.85 15.96,19.85 H8.04 C7.28,19.85 6.85,19.0 7.3,18.4 Z"
        )
        return (
            stroke_arc(12.0, 12.2, 3.1, -222, 42, 1.7, c)
            + stroke_arc(12.0, 12.2, 5.8, -222, 42, 1.7, c)
            + stroke_arc(12.0, 12.2, 8.5, -222, 42, 1.7, c)
            + f'        <path android:fillColor="{c}" android:pathData="{tri}" />\n'
        )

    def sf_wifi(c: str) -> str:
        return (
            f'        <path android:fillColor="{c}" android:pathData="{dot_path(12.0, 18.2, 1.65)}" />\n'
            f'        <path android:fillColor="{c}" android:pathData="{arc_path(12.0, 18.4, 5.2, 2.05)}" />\n'
            f'        <path android:fillColor="{c}" android:pathData="{arc_path(12.0, 18.4, 9.0, 2.05)}" />\n'
            f'        <path android:fillColor="{c}" android:pathData="{arc_path(12.0, 18.4, 12.8, 2.05)}" />\n'
        )

    def sf_cellular(c: str) -> str:
        return (
            f'        <path android:fillColor="{c}" android:pathData="{dot_path(12.0, 11.2, 1.75)}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="2.1" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" '
            f'android:pathData="M12.0,12.8 V20.0" />\n'
            + stroke_arc(12.0, 11.2, 4.8, -40, 40, 1.85, c)
            + stroke_arc(12.0, 11.2, 8.2, -42, 42, 1.85, c)
            + stroke_arc(12.0, 11.2, 4.8, 140, 220, 1.85, c)
            + stroke_arc(12.0, 11.2, 8.2, 138, 222, 1.85, c)
        )

    def sf_bluetooth(c: str) -> str:
        return (
            f'        <path android:strokeColor="{c}" android:strokeWidth="2.0" '
            f'android:strokeLineCap="round" android:strokeLineJoin="round" android:fillColor="#00000000" '
            f'android:pathData="M7.2,7.8 L16.8,16.0 L12.0,20.2 V3.8 L16.8,8.0 L7.2,16.2" />\n'
        )

    def sf_airplane(c: str) -> str:
        d = (
            "M21.0,12.0 C21.0,12.85 20.05,13.4 18.55,13.4 H13.15 L6.75,20.85 "
            "C6.55,21.08 6.22,21.15 5.95,21.04 L5.0,20.68 C4.7,20.56 4.56,20.22 4.7,19.93 "
            "L8.25,13.4 H4.35 L2.45,15.85 C2.32,16.02 2.1,16.08 1.9,16.02 L1.15,15.76 "
            "C0.92,15.68 0.8,15.42 0.92,15.19 L2.65,12.0 L0.92,8.81 "
            "C0.8,8.58 0.92,8.32 1.15,8.24 L1.9,7.98 C2.1,7.92 2.32,7.98 2.45,8.15 "
            "L4.35,10.6 H8.25 L4.7,4.07 C4.56,3.78 4.7,3.44 5.0,3.32 L5.95,2.96 "
            "C6.22,2.85 6.55,2.92 6.75,3.15 L13.15,10.6 H18.55 C20.05,10.6 21.0,11.15 21.0,12.0 Z"
        )
        return f'        <path android:fillColor="{c}" android:pathData="{d}" />\n'

    def sf_hotspot(c: str) -> str:
        return (
            f'        <path android:strokeColor="{c}" android:strokeWidth="2.0" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" '
            f'android:pathData="M11.3,8.6 A3.9,3.9 0 0,0 6.2,7.9 H5.8 A3.9,3.9 0 0,0 5.8,16.1 H6.2 A3.9,3.9 0 0,0 10.1,12.0" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="2.0" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" '
            f'android:pathData="M12.7,15.4 A3.9,3.9 0 0,0 17.8,16.1 H18.2 A3.9,3.9 0 0,0 18.2,7.9 H17.8 A3.9,3.9 0 0,0 13.9,12.0" />\n'
        )

    def sf_rotation_lock(c: str) -> str:
        lock_body = (
            "M9.0,11.0 H15.0 A1.4,1.4 0 0,1 16.4,12.4 V15.8 A1.4,1.4 0 0,1 15.0,17.2 "
            "H9.0 A1.4,1.4 0 0,1 7.6,15.8 V12.4 A1.4,1.4 0 0,1 9.0,11.0 Z"
        )
        shackle = "M9.8,11.0 V9.0 A2.2,2.2 0 0,1 14.2,9.0 V11.0"
        arrow_arc = "M19.5,11.5 A7.6,7.6 0 1,1 14.8,4.9"
        arrow_head = "M15.4,3.1 L17.3,5.5 L14.1,6.4"
        return (
            f'        <path android:fillColor="{c}" android:pathData="{lock_body}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.65" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" android:pathData="{shackle}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.85" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" android:pathData="{arrow_arc}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.85" '
            f'android:strokeLineCap="round" android:strokeLineJoin="round" android:fillColor="#00000000" '
            f'android:pathData="{arrow_head}" />\n'
        )

    def sf_dark_mode(c: str) -> str:
        ring = dot_path(12.0, 12.0, 8.6)
        half = "M12.0,3.4 A8.6,8.6 0 0,0 12.0,20.6 Z"
        return (
            f'        <path android:strokeColor="{c}" android:strokeWidth="2.0" '
            f'android:fillColor="#00000000" android:pathData="{ring}" />\n'
            f'        <path android:fillColor="{c}" android:pathData="{half}" />\n'
        )

    def sf_auto_brightness(c: str) -> str:
        rays = []
        for k in range(8):
            ang = math.radians(k * 45.0)
            x0, y0 = 12.0 + 7.6 * math.cos(ang), 12.0 + 7.6 * math.sin(ang)
            x1, y1 = 12.0 + 9.7 * math.cos(ang), 12.0 + 9.7 * math.sin(ang)
            rays.append(f"M{x0:.3f},{y0:.3f} L{x1:.3f},{y1:.3f}")
        ring = dot_path(12.0, 12.0, 5.4)
        letter_a = "M9.8,14.8 L12.0,9.1 L14.2,14.8 M10.6,13.1 H13.4"
        return (
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.85" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" '
            f'android:pathData="{" ".join(rays)}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.8" '
            f'android:fillColor="#00000000" android:pathData="{ring}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.65" '
            f'android:strokeLineCap="round" android:strokeLineJoin="round" android:fillColor="#00000000" '
            f'android:pathData="{letter_a}" />\n'
        )

    def sf_moon(c: str) -> str:
        d = moon_path(11.0, 12.4, 8.2, 14.6, 9.2, 6.8)
        return f'        <path android:fillColor="{c}" android:pathData="{d}" />\n'

    def sf_bell(c: str, slash: bool = False) -> str:
        if not slash:
            bell = (
                "M12.0,3.2 C8.7,3.2 6.4,5.7 6.2,9.1 L5.9,13.2 C5.8,14.4 5.2,15.5 4.3,16.2 "
                "C3.8,16.6 4.1,17.4 4.75,17.4 H19.25 C19.9,17.4 20.2,16.6 19.7,16.2 "
                "C18.8,15.5 18.2,14.4 18.1,13.2 L17.8,9.1 C17.6,5.7 15.3,3.2 12.0,3.2 Z"
            )
            clapper = "M9.6,18.4 H14.4 C14.1,19.7 13.15,20.5 12.0,20.5 C10.85,20.5 9.9,19.7 9.6,18.4 Z"
            return (
                f'        <path android:fillColor="{c}" android:pathData="{bell}" />\n'
                f'        <path android:fillColor="{c}" android:pathData="{clapper}" />\n'
            )
        slash_bar = (
            "M3.9,4.2 C4.2,3.9 4.7,3.9 5.0,4.2 L19.8,19.0 "
            "C20.1,19.3 20.1,19.8 19.8,20.1 C19.5,20.4 19.0,20.4 18.7,20.1 "
            "L3.9,5.3 C3.6,5.0 3.6,4.5 3.9,4.2 Z"
        )
        top_bell = (
            "M12.0,3.2 C15.3,3.2 17.6,5.7 17.8,9.1 L18.1,13.2 "
            "C18.15,14.0 18.45,14.8 18.9,15.4 L8.1,4.6 C9.2,3.7 10.5,3.2 12.0,3.2 Z"
        )
        bot_bell = (
            "M6.1,8.8 L14.7,17.4 H4.75 C4.1,17.4 3.8,16.6 4.3,16.2 "
            "C5.2,15.5 5.8,14.4 5.9,13.2 Z"
        )
        clapper = "M9.6,18.4 H14.4 C14.1,19.7 13.15,20.5 12.0,20.5 C10.85,20.5 9.9,19.7 9.6,18.4 Z"
        return (
            f'        <path android:fillColor="{c}" android:pathData="{slash_bar}" />\n'
            f'        <path android:fillColor="{c}" android:pathData="{top_bell}" />\n'
            f'        <path android:fillColor="{c}" android:pathData="{bot_bell}" />\n'
            f'        <path android:fillColor="{c}" android:pathData="{clapper}" />\n'
        )

    def sf_vibrate(c: str) -> str:
        phone = (
            "M9.0,4.2 H15.0 A1.7,1.7 0 0,1 16.7,5.9 V18.1 A1.7,1.7 0 0,1 15.0,19.8 "
            "H9.0 A1.7,1.7 0 0,1 7.3,18.1 V5.9 A1.7,1.7 0 0,1 9.0,4.2 Z"
        )
        waves = (
            "M4.6,8.0 C3.9,9.2 3.9,14.8 4.6,16.0 M2.4,9.6 C1.8,10.6 1.8,13.4 2.4,14.4 "
            "M19.4,8.0 C20.1,9.2 20.1,14.8 19.4,16.0 M21.6,9.6 C22.2,10.6 22.2,13.4 21.6,14.4"
        )
        return (
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.9" '
            f'android:fillColor="#00000000" android:pathData="{phone}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.7" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" android:pathData="{waves}" />\n'
        )

    def sf_power_save(c: str) -> str:
        body = (
            "M5.0,6.6 H17.2 A2.5,2.5 0 0,1 19.7,9.1 V14.9 A2.5,2.5 0 0,1 17.2,17.4 "
            "H5.0 A2.5,2.5 0 0,1 2.5,14.9 V9.1 A2.5,2.5 0 0,1 5.0,6.6 Z"
        )
        cap = "M20.7,9.9 A1.4,2.1 0 0,1 20.7,14.1 Z"
        plus = "M11.1,9.2 V14.8 M8.3,12.0 H13.9"
        return (
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.8" '
            f'android:fillColor="#00000000" android:pathData="{body}" />\n'
            f'        <path android:fillColor="{c}" android:pathData="{cap}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.85" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" android:pathData="{plus}" />\n'
        )

    def sf_flashlight(c: str, on: bool) -> str:
        torch = (
            "M7.8,7.0 H16.2 V9.1 L14.1,11.6 V20.0 C14.1,20.75 13.5,21.3 12.75,21.3 H11.25 "
            "C10.5,21.3 9.9,20.75 9.9,20.0 V11.6 L7.8,9.1 Z"
        )
        rays = "M12.0,2.5 V4.9 M8.0,3.2 L9.2,5.1 M16.0,3.2 L14.8,5.1"
        if on:
            return (
                f'        <path android:fillColor="{c}" android:pathData="{torch}" />\n'
                f'        <path android:strokeColor="{c}" android:strokeWidth="1.75" '
                f'android:strokeLineCap="round" android:fillColor="#00000000" android:pathData="{rays}" />\n'
            )
        return (
            f'        <path android:fillColor="{c}" android:pathData="{torch}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.9" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" '
            f'android:pathData="M4.6,4.6 L19.4,19.4" />\n'
        )

    def sf_location(c: str) -> str:
        d = (
            "M19.8,4.2 C20.05,4.1 20.3,4.35 20.2,4.6 L13.4,20.4 "
            "C13.26,20.72 12.78,20.66 12.7,20.32 L11.45,13.65 "
            "C11.41,13.45 11.25,13.29 11.05,13.25 L4.38,12.0 "
            "C4.04,11.92 3.98,11.44 4.3,11.3 Z"
        )
        return f'        <path android:fillColor="{c}" android:pathData="{d}" />\n'

    def sf_screenshot(c: str) -> str:
        corners = (
            "M4.0,8.2 V5.6 A1.6,1.6 0 0,1 5.6,4.0 H8.2 "
            "M15.8,4.0 H18.4 A1.6,1.6 0 0,1 20.0,5.6 V8.2 "
            "M20.0,15.8 V18.4 A1.6,1.6 0 0,1 18.4,20.0 H15.8 "
            "M8.2,20.0 H5.6 A1.6,1.6 0 0,1 4.0,18.4 V15.8"
        )
        inner = (
            "M8.6,8.2 H15.4 A1.2,1.2 0 0,1 16.6,9.4 V14.6 A1.2,1.2 0 0,1 15.4,15.8 "
            "H8.6 A1.2,1.2 0 0,1 7.4,14.6 V9.4 A1.2,1.2 0 0,1 8.6,8.2 Z"
        )
        return (
            f'        <path android:strokeColor="{c}" android:strokeWidth="1.95" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" android:pathData="{corners}" />\n'
            f'        <path android:fillColor="{c}" android:pathData="{inner}" />\n'
        )

    def sf_lock(c: str) -> str:
        body = (
            "M6.8,10.2 H17.2 A2.0,2.0 0 0,1 19.2,12.2 V18.8 A2.0,2.0 0 0,1 17.2,20.8 "
            "H6.8 A2.0,2.0 0 0,1 4.8,18.8 V12.2 A2.0,2.0 0 0,1 6.8,10.2 Z"
        )
        shackle = "M8.3,10.2 V7.4 A3.7,3.7 0 0,1 15.7,7.4 V10.2"
        return (
            f'        <path android:fillColor="{c}" android:pathData="{body}" />\n'
            f'        <path android:strokeColor="{c}" android:strokeWidth="2.1" '
            f'android:strokeLineCap="round" android:fillColor="#00000000" android:pathData="{shackle}" />\n'
        )

    def sf_gear(c: str) -> str:
        pts = []
        n_teeth = 8
        for i in range(n_teeth):
            mid = i * (2.0 * math.pi / n_teeth)
            for da, r in [(-0.22, 6.7), (-0.11, 9.2), (0.11, 9.2), (0.22, 6.7)]:
                a = mid + da
                pts.append((12.0 + r * math.cos(a), 12.0 + r * math.sin(a)))
        outer = "M" + " L".join(f"{x:.2f},{y:.2f}" for x, y in pts) + " Z"
        hole = dot_path(12.0, 12.0, 3.2)
        return (
            f'        <path android:fillColor="{c}" android:fillType="evenOdd" '
            f'android:pathData="{outer} {hole}" />\n'
        )

    def write_media_toggle_avd(out_path: str, to_pause: bool) -> None:
        play_a0, play_a1 = ("1.0", "0.0") if to_pause else ("0.0", "1.0")
        pause_a0, pause_a1 = ("0.0", "1.0") if to_pause else ("1.0", "0.0")
        s = 56.0 / 20.0
        tx = 60.0 - 12.0 * s
        ty = 60.0 - 12.0 * s
        xml = (
            '<animated-vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
            '    xmlns:aapt="http://schemas.android.com/aapt">\n'
            '    <aapt:attr name="android:drawable">\n'
            '        <vector\n'
            '            android:width="120dp"\n'
            '            android:height="120dp"\n'
            '            android:viewportWidth="120"\n'
            '            android:viewportHeight="120">\n'
            f'            <group android:translateX="{tx:.3f}" android:translateY="{ty:.3f}" '
            f'android:scaleX="{s:.4f}" android:scaleY="{s:.4f}">\n'
            f'                <path android:name="play_tri" android:fillColor="#ffffffff" '
            f'android:fillAlpha="{play_a0}" android:pathData="{sf_play_d()}" />\n'
            f'                <path android:name="pause_bars" android:fillColor="#ffffffff" '
            f'android:fillAlpha="{pause_a0}" android:pathData="{sf_pause_d()}" />\n'
            '            </group>\n'
            '        </vector>\n'
            '    </aapt:attr>\n'
            '    <target android:name="play_tri">\n'
            '        <aapt:attr name="android:animation">\n'
            f'            <objectAnimator android:duration="160" android:propertyName="fillAlpha" '
            f'android:valueFrom="{play_a0}" android:valueTo="{play_a1}" android:valueType="floatType" />\n'
            '        </aapt:attr>\n'
            '    </target>\n'
            '    <target android:name="pause_bars">\n'
            '        <aapt:attr name="android:animation">\n'
            f'            <objectAnimator android:duration="160" android:propertyName="fillAlpha" '
            f'android:valueFrom="{pause_a0}" android:valueTo="{pause_a1}" android:valueType="floatType" />\n'
            '        </aapt:attr>\n'
            '    </target>\n'
            '</animated-vector>\n'
        )
        with open(out_path, "w", encoding="utf-8", newline="\n") as f:
            f.write(xml)

    # ---- Part A: overlay_cc (miui.systemui.plugin) ----
    cc_count = 0
    write_avd(os.path.join(cc_out_dir, "ic_brightness_slider_animate_icon.xml"),
              "102dp", "102dp", 102, 102, xform(sf_sun("#ff959595"), 102, 66))
    write_vec_str(os.path.join(cc_out_dir, "ic_brightness_slider.xml"),
                  "26dp", "26dp", 26, 26, xform(sf_sun("#ffffffff"), 26, 20))

    write_avd(os.path.join(cc_out_dir, "ic_miui_volume_media_animate_icon.xml"),
              "102dp", "102dp", 102, 102, xform(sf_speaker("#ff959595", False), 102, 66))
    write_avd(os.path.join(cc_out_dir, "ic_miplay_volume_media_animate_icon.xml"),
              "102dp", "102dp", 102, 102, xform(sf_speaker("#ff6e747b", False), 102, 66))
    write_vec_str(os.path.join(cc_out_dir, "ic_miui_volume_media.xml"),
                  "28dp", "28dp", 28, 28, xform(sf_speaker("#ffffffff", False), 28, 21))
    write_vec_str(os.path.join(cc_out_dir, "ic_miui_volume_media_mute.xml"),
                  "28dp", "28dp", 28, 28, xform(sf_speaker("#ffffffff", True), 28, 21))

    write_avd(os.path.join(cc_out_dir, "ic_media_prev.xml"),
              "120dp", "120dp", 120, 120, xform(sf_backward("#ffffffff"), 120, 52))
    write_avd(os.path.join(cc_out_dir, "ic_media_next.xml"),
              "120dp", "120dp", 120, 120, xform(sf_forward("#ffffffff"), 120, 52))
    write_avd(os.path.join(cc_out_dir, "ic_media_play.xml"),
              "120dp", "120dp", 120, 120,
              xform(f'        <path android:fillColor="#ffffffff" android:pathData="{sf_play_d()}" />\n', 120, 56))
    write_media_toggle_avd(os.path.join(cc_out_dir, "ic_media_play_animation.xml"), to_pause=False)
    write_media_toggle_avd(os.path.join(cc_out_dir, "ic_media_pause_animation.xml"), to_pause=True)
    write_avd(os.path.join(cc_out_dir, "miplay_detail_play.xml"),
              "120dp", "120dp", 120, 120,
              xform(f'        <path android:fillColor="#ffffffff" android:pathData="{sf_play_d()}" />\n', 120, 56))
    write_avd(os.path.join(cc_out_dir, "miplay_detail_pause.xml"),
              "120dp", "120dp", 120, 120,
              xform(f'        <path android:fillColor="#ffffffff" android:pathData="{sf_pause_d()}" />\n', 120, 56))

    write_vec_str(os.path.join(cc_out_dir, "miplay_view_prev.xml"),
                  "76dp", "76dp", 76, 76, xform(sf_backward("#ffffffff"), 76, 38))
    write_vec_str(os.path.join(cc_out_dir, "miplay_view_next.xml"),
                  "76dp", "76dp", 76, 76, xform(sf_forward("#ffffffff"), 76, 38))
    write_vec_str(os.path.join(cc_out_dir, "miplay_view_play.xml"),
                  "76dp", "76dp", 76, 76,
                  xform(f'        <path android:fillColor="#ffffffff" android:pathData="{sf_play_d()}" />\n', 76, 40))
    write_vec_str(os.path.join(cc_out_dir, "miplay_view_pause.xml"),
                  "76dp", "76dp", 76, 76,
                  xform(f'        <path android:fillColor="#ffffffff" android:pathData="{sf_pause_d()}" />\n', 76, 40))

    write_vec_str(os.path.join(cc_out_dir, "ic_media_device_default.xml"),
                  "32dp", "32dp", 32, 32, xform(sf_airplay("#ffffffff"), 32, 22))
    write_vec_str(os.path.join(cc_out_dir, "miplay_select_device.xml"),
                  "32dp", "32dp", 32, 32, xform(sf_airplay("#ffffffff"), 32, 22))
    write_vec_str(os.path.join(cc_out_dir, "ic_qs_cast_rect.xml"),
                  "31dp", "31dp", 31, 31, xform(sf_airplay("#ffffffff"), 31, 22))
    cc_count += 20

    # ---- Part B: overlay (com.android.systemui) 16 QS Tile Groups ----
    cc_avd_tiles = [
        ("ic_cc_qs_wifi_on", sf_wifi("#ffffffff")),
        ("ic_cc_qs_wifi_off", sf_wifi("#ffffffff")),
        ("ic_cc_qs_cellular_on", sf_cellular("#ffffffff")),
        ("ic_cc_qs_cellular_off", sf_cellular("#ffffffff")),
        ("ic_cc_qs_bluetooth_on", sf_bluetooth("#ffffffff")),
        ("ic_cc_qs_bluetooth_off", sf_bluetooth("#ffffffff")),
        ("ic_cc_qs_airplane_on", sf_airplane("#ffffffff")),
        ("ic_cc_qs_airplane_off", sf_airplane("#ffffffff")),
        ("ic_cc_qs_hotspot_on", sf_hotspot("#ffffffff")),
        ("ic_cc_qs_hotspot_off", sf_hotspot("#ffffffff")),
        ("ic_cc_qs_rotation_lock_on", sf_rotation_lock("#ffffffff")),
        ("ic_cc_qs_rotation_lock_off", sf_rotation_lock("#ffffffff")),
        ("ic_cc_qs_night_mode_on", sf_dark_mode("#ffffffff")),
        ("ic_cc_qs_night_mode_off", sf_dark_mode("#ffffffff")),
        ("ic_cc_qs_auto_brightness_on", sf_auto_brightness("#ffffffff")),
        ("ic_cc_qs_auto_brightness_off", sf_auto_brightness("#ffffffff")),
        ("ic_cc_qs_quiet_on", sf_moon("#ff7767f9")),
        ("ic_cc_qs_quiet_off", sf_moon("#ffffffff")),
        ("ic_cc_qs_mute_on", sf_bell("#ffffffff", slash=True)),
        ("ic_cc_qs_mute_off", sf_bell("#ffffffff", slash=False)),
        ("ic_cc_qs_vibrate_on", sf_vibrate("#ffffffff")),
        ("ic_cc_qs_vibrate_off", sf_vibrate("#ffffffff")),
        ("ic_cc_qs_power_save_on", sf_power_save("#ffffffff")),
        ("ic_cc_qs_power_save_off", sf_power_save("#ffffffff")),
        ("ic_cc_qs_flashlight_on", sf_flashlight("#ffffffff", True)),
        ("ic_cc_qs_flashlight_off", sf_flashlight("#ffffffff", False)),
    ]
    for name, glyph in cc_avd_tiles:
        write_avd(os.path.join(out_dir, f"{name}.xml"), "204dp", "204dp", 204, 204,
                  xform(glyph, 204, 78))
        count += 1

    cc_vec_tiles = [
        ("ic_cc_qs_location_on", 35, 26, sf_location("#ffffffff")),
        ("ic_cc_qs_location_off", 35, 26, sf_location("#ffffffff")),
        ("ic_cc_qs_gps_on", 26, 20, sf_location("#ffffffff")),
        ("ic_cc_qs_gps_off", 26, 20, sf_location("#ffffffff")),
        ("ic_cc_qs_screen_shot_off", 35, 26, sf_screenshot("#ffffffff")),
        ("ic_cc_qs_screen_lock_off", 35, 26, sf_lock("#ffffffff")),
        ("ic_cc_qs_settings", 35, 26, sf_gear("#ffffffff")),
    ]
    for name, vp, vis, glyph in cc_vec_tiles:
        write_vec_str(os.path.join(out_dir, f"{name}.xml"), f"{vp}dp", f"{vp}dp", vp, vp,
                      xform(glyph, vp, vis))
        count += 1

    # Secondary/legacy ic_qs_* tiles (exact root type, dp, vp, day/night colors)
    DAY_DIS = "#ff5c5d5e"
    NIGHT_DIS = "#ccffffff"
    EN_COL = "#ffffffff"

    def emit_qs(name: str, is_avd: bool, dp: str, vp: int, vis: float,
                builder, mode: str) -> None:
        nonlocal count
        if mode == "en":
            body = xform(builder(EN_COL), vp, vis)
            p = os.path.join(out_dir, f"{name}.xml")
            (write_avd if is_avd else write_vec_str)(p, dp, dp, vp, vp, body)
            count += 1
        elif mode == "dis":
            for target_dir, col in [(out_dir, DAY_DIS), (night_out_dir, NIGHT_DIS)]:
                body = xform(builder(col), vp, vis)
                p = os.path.join(target_dir, f"{name}.xml")
                (write_avd if is_avd else write_vec_str)(p, dp, dp, vp, vp, body)
                count += 1
        elif mode == "dark0c":
            body = xform(builder("#ff0c0c0c"), vp, vis)
            p = os.path.join(out_dir, f"{name}.xml")
            (write_avd if is_avd else write_vec_str)(p, dp, dp, vp, vp, body)
            count += 1

    emit_qs("ic_qs_wifi_on", True, "21.33dp", 44, 34, sf_wifi, "dark0c")
    emit_qs("ic_qs_wifi_off", True, "21.33dp", 44, 34, sf_wifi, "dark0c")
    emit_qs("ic_qs_data_on", True, "21.33dp", 64, 50, sf_cellular, "dis")
    emit_qs("ic_qs_data_off", True, "21.33dp", 64, 50, sf_cellular, "en")
    emit_qs("ic_qs_data_disabled", False, "21.33dp", 64, 50, sf_cellular, "dis")
    emit_qs("ic_qs_bluetooth_on", True, "21.33dp", 108, 84, sf_bluetooth, "en")
    emit_qs("ic_qs_bluetooth_off", True, "21.33dp", 108, 84, sf_bluetooth, "dis")
    emit_qs("ic_qs_hotspot_enabled", False, "21.33dp", 30, 23, sf_hotspot, "en")
    emit_qs("ic_qs_hotspot_disabled", False, "21.33dp", 30, 23, sf_hotspot, "dis")
    emit_qs("ic_qs_auto_rotate_enabled", True, "21.33dp", 64, 50, sf_rotation_lock, "dis")
    emit_qs("ic_qs_auto_rotate_disabled", True, "21.33dp", 64, 50, sf_rotation_lock, "dis")
    emit_qs("ic_qs_night_mode_on", False, "21.33dp", 64, 50, sf_dark_mode, "en")
    emit_qs("ic_qs_night_mode_off", False, "21.33dp", 64, 50, sf_dark_mode, "dis")
    emit_qs("ic_qs_brightness_auto", True, "21.33dp", 64, 50, sf_auto_brightness, "dis")
    emit_qs("ic_qs_brightness_manual", True, "21.33dp", 64, 50, sf_auto_brightness, "en")
    emit_qs("ic_qs_dnd_on", True, "46dp", 130, 60, sf_moon, "dis")
    emit_qs("ic_qs_dnd_off", True, "21.33dp", 64, 50, sf_moon, "en")
    emit_qs("ic_qs_mute_on", True, "21.33dp", 64, 50, lambda c: sf_bell(c, True), "en")
    emit_qs("ic_qs_mute_off", True, "21.33dp", 64, 50, lambda c: sf_bell(c, False), "dis")
    emit_qs("ic_qs_vibrate_on", True, "46dp", 130, 60, sf_vibrate, "dis")
    emit_qs("ic_qs_vibrate_off", True, "21.33dp", 64, 50, sf_vibrate, "en")
    emit_qs("ic_qs_battery_saver_on", True, "21.33dp", 64, 50, sf_power_save, "dis")
    emit_qs("ic_qs_battery_saver_off", True, "21.33dp", 64, 50, sf_power_save, "en")
    emit_qs("ic_qs_flashlight_enabled", True, "21.33dp", 64, 50, lambda c: sf_flashlight(c, True), "dis")
    emit_qs("ic_qs_flashlight_disabled", True, "21.33dp", 64, 50, lambda c: sf_flashlight(c, False), "dis")
    emit_qs("ic_qs_dual_location_enabled", False, "21.33dp", 64, 50, sf_location, "en")
    emit_qs("ic_qs_dual_location_disabled", False, "21.33dp", 64, 50, sf_location, "dis")
    emit_qs("ic_qs_screenshot", False, "21.33dp", 64, 50, sf_screenshot, "dis")
    emit_qs("ic_qs_screenlock", False, "21.33dp", 64, 50, sf_lock, "dis")

    print(f"generated {count} drawables in {out_dir} and {cc_count} drawables in {cc_out_dir}")


if __name__ == "__main__":
    main()
