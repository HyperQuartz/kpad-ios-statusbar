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
    "M5.2,4.2 H20.2 A3.2,3.2 0 0,1 23.4,7.4 V12.6 A3.2,3.2 0 0,1 20.2,15.8 "
    "H5.2 A3.2,3.2 0 0,1 2.0,12.6 V7.4 A3.2,3.2 0 0,1 5.2,4.2 Z"
)

HOLLOW_CAP_D = "M24.4,8.0 A1.4,2.0 0 0,1 24.4,12.0 Z"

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

    print(f"generated {count} drawables in {out_dir}")


if __name__ == "__main__":
    main()
