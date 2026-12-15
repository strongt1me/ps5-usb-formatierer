"""Befehl auf einem eigenen, unsichtbaren Windows-Desktop ausführen: Seine Fenster erscheinen nicht auf dem Bildschirm
(Oberflächentests, Fensteraufnahmen für die README). PrintWindow-Aufnahmen (tools/readme/winshot.py) gelingen dort
genauso wie auf dem sichtbaren Desktop.

    python tools/hidden_desktop.py <logdatei> <befehl ...>

Ausgabe (stdout und stderr) landet in der Logdatei, der Exit-Code wird durchgereicht. Aus Python: run(cmd, log)."""
import ctypes
import subprocess
import sys
from ctypes import wintypes

DESKTOP = "usbfmt_hidden"
GENERIC_ALL = 0x10000000
CREATE_NO_WINDOW = 0x08000000
INFINITE = 0xFFFFFFFF


class STARTUPINFOW(ctypes.Structure):
    _fields_ = [("cb", wintypes.DWORD), ("lpReserved", wintypes.LPWSTR), ("lpDesktop", wintypes.LPWSTR),
                ("lpTitle", wintypes.LPWSTR), ("dwX", wintypes.DWORD), ("dwY", wintypes.DWORD),
                ("dwXSize", wintypes.DWORD), ("dwYSize", wintypes.DWORD), ("dwXCountChars", wintypes.DWORD),
                ("dwYCountChars", wintypes.DWORD), ("dwFillAttribute", wintypes.DWORD), ("dwFlags", wintypes.DWORD),
                ("wShowWindow", wintypes.WORD), ("cbReserved2", wintypes.WORD), ("lpReserved2", ctypes.c_void_p),
                ("hStdInput", wintypes.HANDLE), ("hStdOutput", wintypes.HANDLE), ("hStdError", wintypes.HANDLE)]


class PROCESS_INFORMATION(ctypes.Structure):
    _fields_ = [("hProcess", wintypes.HANDLE), ("hThread", wintypes.HANDLE), ("dwProcessId", wintypes.DWORD),
                ("dwThreadId", wintypes.DWORD)]


def run(cmd, log):
    """cmd (Liste) auf dem unsichtbaren Desktop ausführen, Ausgabe nach log; liefert den Exit-Code"""
    user32 = ctypes.WinDLL("user32", use_last_error=True)
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    user32.CreateDesktopW.restype = wintypes.HANDLE
    user32.CreateDesktopW.argtypes = [wintypes.LPCWSTR, wintypes.LPCWSTR, ctypes.c_void_p, wintypes.DWORD,
                                      wintypes.DWORD, ctypes.c_void_p]
    user32.CloseDesktop.argtypes = [wintypes.HANDLE]
    kernel32.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
    kernel32.GetExitCodeProcess.argtypes = [wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD)]
    kernel32.CloseHandle.argtypes = [wintypes.HANDLE]
    desk = user32.CreateDesktopW(DESKTOP, None, None, 0, GENERIC_ALL, None)
    if not desk:
        raise OSError(f"CreateDesktop fehlgeschlagen ({ctypes.get_last_error()})")
    try:
        # über cmd, damit die Umleitung in die Logdatei auch für Kindprozesse gilt; /s: äußere Anführungszeichen weg
        line = 'cmd /d /s /c "' + subprocess.list2cmdline(cmd) + f' > "{log}" 2>&1"'
        si = STARTUPINFOW()
        si.cb = ctypes.sizeof(si)
        si.lpDesktop = DESKTOP
        pi = PROCESS_INFORMATION()
        if not kernel32.CreateProcessW(None, ctypes.create_unicode_buffer(line), None, None, False, CREATE_NO_WINDOW,
                                       None, None, ctypes.byref(si), ctypes.byref(pi)):
            raise OSError(f"CreateProcess fehlgeschlagen ({ctypes.get_last_error()})")
        kernel32.WaitForSingleObject(pi.hProcess, INFINITE)
        code = wintypes.DWORD()
        kernel32.GetExitCodeProcess(pi.hProcess, ctypes.byref(code))
        kernel32.CloseHandle(pi.hThread)
        kernel32.CloseHandle(pi.hProcess)
        return code.value
    finally:
        user32.CloseDesktop(desk)


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    sys.exit(run(sys.argv[2:], sys.argv[1]))
