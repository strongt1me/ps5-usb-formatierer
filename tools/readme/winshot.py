"""Aufnahme NUR eines eigenen Tk-Fensters über PrintWindow (keine Bildschirmpixel - andere Fenster bleiben außen vor)"""
import ctypes
import os
import time
from ctypes import wintypes

from PIL import Image

user32 = ctypes.WinDLL("user32")
gdi32 = ctypes.WinDLL("gdi32")
dwmapi = ctypes.WinDLL("dwmapi")
dwmapi.DwmGetWindowAttribute.argtypes = [wintypes.HWND, wintypes.DWORD, ctypes.c_void_p, wintypes.DWORD]
dwmapi.DwmGetWindowAttribute.restype = ctypes.c_long
user32.GetWindowRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
user32.GetWindowDC.argtypes = [wintypes.HWND]
user32.GetWindowDC.restype = wintypes.HDC
user32.ReleaseDC.argtypes = [wintypes.HWND, wintypes.HDC]
user32.PrintWindow.argtypes = [wintypes.HWND, wintypes.HDC, wintypes.UINT]
user32.SendMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
gdi32.CreateCompatibleDC.argtypes = [wintypes.HDC]
gdi32.CreateCompatibleDC.restype = wintypes.HDC
gdi32.CreateCompatibleBitmap.argtypes = [wintypes.HDC, ctypes.c_int, ctypes.c_int]
gdi32.CreateCompatibleBitmap.restype = wintypes.HBITMAP
gdi32.SelectObject.argtypes = [wintypes.HDC, wintypes.HGDIOBJ]
gdi32.SelectObject.restype = wintypes.HGDIOBJ
gdi32.DeleteObject.argtypes = [wintypes.HGDIOBJ]
gdi32.DeleteDC.argtypes = [wintypes.HDC]
gdi32.GetDIBits.argtypes = [wintypes.HDC, wintypes.HBITMAP, wintypes.UINT, wintypes.UINT, ctypes.c_void_p,
                            ctypes.c_void_p, wintypes.UINT]


class BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [("biSize", wintypes.DWORD), ("biWidth", ctypes.c_long), ("biHeight", ctypes.c_long),
                ("biPlanes", wintypes.WORD), ("biBitCount", wintypes.WORD), ("biCompression", wintypes.DWORD),
                ("biSizeImage", wintypes.DWORD), ("biXPelsPerMeter", ctypes.c_long),
                ("biYPelsPerMeter", ctypes.c_long), ("biClrUsed", wintypes.DWORD), ("biClrImportant", wintypes.DWORD)]


def grab_window(widget, path, tries=5):
    """Fensterbild nach path. Ein Fenster, das gerade nicht dargestellt ist (einmal kam 103 x 34 statt des Fensters),
    wird erneut nach vorn geholt; bleibt es zu klein, bricht die Aufnahme ab, statt ein unbrauchbares Bild zu speichern."""
    top = widget.winfo_toplevel()
    for n in range(tries):
        im = _grab(int(top.wm_frame(), 16))
        if im.width >= MIN_W and im.height >= MIN_H:
            im.save(path)
            return
        top.deiconify()
        top.lift()
        top.update()
        time.sleep(0.5 * (n + 1))
    raise RuntimeError(f"Fensteraufnahme {os.path.basename(path)}: nur {im.width} x {im.height} Pixel")


MIN_W, MIN_H = 400, 300


def _grab(hwnd):
    r = wintypes.RECT()
    user32.GetWindowRect(hwnd, ctypes.byref(r))
    w, h = r.right - r.left, r.bottom - r.top
    wdc = user32.GetWindowDC(hwnd)
    mdc = gdi32.CreateCompatibleDC(wdc)
    bmp = gdi32.CreateCompatibleBitmap(wdc, w, h)
    old = gdi32.SelectObject(mdc, bmp)
    # Titelleiste als aktiv zeichnen: auf einem unsichtbaren Desktop (tools/hidden_desktop.py) ist das Fenster nie im
    # Vordergrund, der Titel wäre sonst grau
    user32.SendMessageW(hwnd, 0x0086, 1, 0)   # WM_NCACTIVATE
    user32.PrintWindow(hwnd, mdc, 2)   # PW_RENDERFULLCONTENT
    bi = BITMAPINFOHEADER(ctypes.sizeof(BITMAPINFOHEADER), w, -h, 1, 32, 0, 0, 0, 0, 0, 0)
    buf = ctypes.create_string_buffer(w * h * 4)
    gdi32.GetDIBits(mdc, bmp, 0, h, buf, ctypes.byref(bi), 0)
    gdi32.SelectObject(mdc, old)
    gdi32.DeleteObject(bmp)
    gdi32.DeleteDC(mdc)
    user32.ReleaseDC(hwnd, wdc)
    im = Image.frombuffer("RGB", (w, h), buf, "raw", "BGRX", 0, 1)
    # GetWindowRect zählt die unsichtbaren Ziehränder mit (links, rechts, unten); PrintWindow zeichnet das Fenster an
    # seiner Stelle darin, die Ränder bleiben schwarz: auf den sichtbaren Rahmen zuschneiden (DWMWA_EXTENDED_FRAME_BOUNDS,
    # um den Versatz der Ränder verschoben - sonst fehlt rechts ein Streifen des Fensters)
    vis = wintypes.RECT()
    if dwmapi.DwmGetWindowAttribute(hwnd, 9, ctypes.byref(vis), ctypes.sizeof(vis)) == 0:
        dx, dy = vis.left - r.left, vis.top - r.top
        vw, vh = vis.right - vis.left, vis.bottom - vis.top
        if dx >= 0 and dy >= 0 and 0 < vw and dx + vw <= w and 0 < vh and dy + vh <= h:
            im = im.crop((dx, dy, dx + vw, dy + vh))
    return im.crop(_dark_trim(im))


def _dark_trim(im, title=45):
    """Ränder, die unterhalb der Titelleiste reines Schwarz sind (übrig, wenn der sichtbare Rahmen nicht bekannt war).
    Nur echtes Schwarz: ein sehr dunkles Design (Spalten in fast schwarz) bleibt so ganz."""
    w, h = im.size
    if w < 100 or h < title + 50:   # zu klein für Ränder - grab_window verwirft es ohnehin
        return 0, 0, w, h
    px = im.load()

    def dark_col(x):
        return all(max(px[x, y]) <= 2 for y in range(title, h - 2, 7))

    def dark_row(y):
        return all(max(px[x, y]) <= 2 for x in range(20, w - 20, 7))
    left, right, bottom = 0, w, h
    while left < 40 and dark_col(left):
        left += 1
    while right > w - 40 and dark_col(right - 1):
        right -= 1
    while bottom > h - 40 and dark_row(bottom - 1):
        bottom -= 1
    return left, 0, right, bottom
