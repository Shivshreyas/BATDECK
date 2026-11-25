"""Processes and files on Windows: ending a command's whole tree, opening a script in its editor."""
import os
import subprocess
import sys
import contextlib


@contextlib.contextmanager
def shell_thread():
    """ShellExecute handlers may use COM on the calling action thread."""
    if sys.platform != 'win32':
        yield
        return
    import ctypes
    ole32 = ctypes.WinDLL('ole32')
    ole32.CoInitializeEx.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
    ole32.CoInitializeEx.restype = ctypes.c_long
    # A thread already initialized in another apartment can still use COM.
    result = ole32.CoInitializeEx(None, 2)
    try:
        yield
    finally:
        if result in (0, 1):
            ole32.CoUninitialize()

# Popen.terminate() ends only the plugin itself and leaves its child processes running: kill the whole tree instead.
# Only where taskkill exists: another system that loads this package (a development machine) keeps terminate-and-wait.
STOP_BY_KILLING_TREE = sys.platform == 'win32'


def name_process(name: str) -> None:
    """Windows lists a program by its file name (python.exe), which cannot be changed from inside; nothing to do."""


def spawn_options() -> dict:
    """Extra keyword arguments for subprocess.Popen: no console window, and a new process group."""
    from process_flags import NEW_PROCESS_GROUP, NO_WINDOW
    return {'creationflags': NO_WINDOW | NEW_PROCESS_GROUP}


def kill_tree(pid: int) -> None:
    """End a process and everything it started (taskkill /T), without a console window."""
    if os.name != 'nt':  # a development machine that is not Windows: end the process itself
        import signal
        try:
            os.kill(pid, signal.SIGKILL)
        except OSError:
            pass
        return
    subprocess.run(['taskkill', '/F', '/T', '/PID', str(pid)], check=False,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                   creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))


def edit_script(path: str) -> None:
    """Open a script in the user's editor: the file type's edit verb, else Notepad."""
    try:
        os.startfile(path, 'edit')
    except OSError:
        subprocess.Popen(['notepad.exe', path])


def open_target(target: str) -> None:
    """Open a file, folder, address or program the way the shell does, and find a program that moved."""
    from action_preview import URI_SCHEME
    from platform_windows.programs import locate
    # %NAME% only in a path: in an address it would send this PC's environment to the site
    expanded = target if URI_SCHEME.match(target) else os.path.expandvars(target)
    path = expanded if os.path.exists(expanded) else locate(expanded) or expanded
    if expanded.lower() == 'shell:mycomputerfolder':
        launch_visible([os.path.join(os.environ['WINDIR'], 'explorer.exe'), 'shell:MyComputerFolder'])
        return
    try:
        if str(path).lower().endswith('.exe'):
            arguments = [path]
            if expanded.lower() == 'wt.exe':
                arguments += ['-w', 'new']
            launch_visible(arguments)
            return
        with shell_thread():
            shell_open(path)
    except OSError as exc:
        # Windows Terminal's Store execution alias can reject ShellExecute.
        # Only pass a fixed command to cmd; arbitrary targets remain shell-free.
        if getattr(exc, 'winerror', None) != 1920 or expanded.lower() != 'wt.exe':
            raise
        launch_visible(['cmd.exe', '/c', 'start', '', 'wt.exe', '-w', 'new'])


def launch_visible(arguments):
    startup = subprocess.STARTUPINFO()
    startup.dwFlags = subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = 1
    subprocess.Popen(arguments, startupinfo=startup, close_fds=True)


def shell_open(path):
    """Complete shell dispatch before a worker without a message loop returns."""
    import ctypes
    from ctypes import wintypes

    class SHELLEXECUTEINFO(ctypes.Structure):
        _fields_ = [('cbSize', wintypes.DWORD), ('fMask', wintypes.ULONG),
                    ('hwnd', wintypes.HWND), ('lpVerb', wintypes.LPCWSTR),
                    ('lpFile', wintypes.LPCWSTR), ('lpParameters', wintypes.LPCWSTR),
                    ('lpDirectory', wintypes.LPCWSTR), ('nShow', ctypes.c_int),
                    ('hInstApp', wintypes.HINSTANCE), ('lpIDList', ctypes.c_void_p),
                    ('lpClass', wintypes.LPCWSTR), ('hkeyClass', wintypes.HKEY),
                    ('dwHotKey', wintypes.DWORD), ('hIcon', wintypes.HANDLE),
                    ('hProcess', wintypes.HANDLE)]

    execute = ctypes.WinDLL('shell32', use_last_error=True).ShellExecuteExW
    execute.argtypes = [ctypes.POINTER(SHELLEXECUTEINFO)]
    execute.restype = wintypes.BOOL
    info = SHELLEXECUTEINFO()
    info.cbSize = ctypes.sizeof(info)
    info.fMask = 0x100 | 0x400  # SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI
    info.lpVerb, info.lpFile, info.nShow = 'open', str(path), 1
    if not execute(ctypes.byref(info)):
        raise ctypes.WinError(ctypes.get_last_error())


def open_path(path) -> None:
    """Open a file or folder with the program Windows has for it."""
    os.startfile(path)  # noqa: S606 - the user's own file or folder


def notification_beep() -> None:
    """The system "asterisk" sound, for a timer that ran out."""
    if os.name != 'nt':
        return
    import winsound
    winsound.MessageBeep(winsound.MB_ICONASTERISK)
