"""Makes the package for another PC: dist/yuukii-<version>-win64.zip. Run in the project root: python release.py"""
import ctypes, io, os, re, shutil, struct, subprocess, zipfile
from ctypes import wintypes

README = """yuukii {version} - a terminal for AI agents
snow settles. the work stays.

INSTALL
1. Unzip the whole folder. Keep the files together.
2. Run yuukii.exe.
3. Windows can say "Windows protected your PC", because the app has no paid signature.
   Click "More info", then "Run anyway".

YOU NEED
- Windows 10 (version 1809 or later) or Windows 11, 64 bit.
- Optional: PowerShell 7 and the Cascadia Code Nerd Font (better looks), Git (list of changed
  files), Claude Code, Codex or agy (the agent features), fastfetch (settings > fast fetch).

KEYS
Ctrl+Shift+P  command palette (every action and setting)
Ctrl+Shift+T  new shell          Ctrl+Shift+D  split
Ctrl+Shift+W  close shell        Ctrl+Shift+S  change shell type
Ctrl+Shift+U  settings           Ctrl+Shift+E  next theme
Ctrl+Shift+B  sidebar            Ctrl+Shift+G  changes panel
Ctrl+Tab      next shell         Ctrl+= Ctrl+- zoom
Ctrl+Shift+C / V / F             copy, paste, search
Drop a file on the window, or press Ctrl+V with a picture on the clipboard, to type its path.
Theme, cursor, zoom, effects: settings > appearance.

YOUR DATA
Settings are in %APPDATA%\\yuukii. To remove the app, delete this folder and that one.
This is a first version. Tell the sender what broke and what you did before it.
"""


def add_icon(exe, ico):
    data = io.open(ico, 'rb').read()
    k = ctypes.WinDLL('kernel32', use_last_error=True)
    k.BeginUpdateResourceW.restype = wintypes.HANDLE
    k.BeginUpdateResourceW.argtypes = [wintypes.LPCWSTR, wintypes.BOOL]
    k.UpdateResourceW.argtypes = [wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, wintypes.WORD, ctypes.c_char_p, wintypes.DWORD]
    k.EndUpdateResourceW.argtypes = [wintypes.HANDLE, wintypes.BOOL]
    handle = k.BeginUpdateResourceW(exe, False)
    assert handle, ctypes.get_last_error()
    count = struct.unpack_from('<H', data, 4)[0]
    group = struct.pack('<HHH', 0, 1, count)
    for i in range(count):
        w, h, colors, _, planes, bits, size, at = struct.unpack_from('<BBBBHHII', data, 6 + 16 * i)
        group += struct.pack('<BBBBHHIH', w, h, colors, 0, planes, bits, size, i + 1)
        assert k.UpdateResourceW(handle, 3, i + 1, 0x409, data[at:at + size], size), ctypes.get_last_error()
    assert k.UpdateResourceW(handle, 14, 1, 0x409, group, len(group)), ctypes.get_last_error()
    assert k.EndUpdateResourceW(handle, False), ctypes.get_last_error()


def no_console(exe):
    """Marks the program as a window program, so a double click opens no console."""
    with io.open(exe, 'r+b') as f:
        f.seek(0x3c)
        at = struct.unpack('<I', f.read(4))[0] + 24 + 68
        f.seek(at)
        assert struct.unpack('<H', f.read(2))[0] == 3
        f.seek(at)
        f.write(struct.pack('<H', 2))


def find_fastfetch_dir():
    ff = shutil.which('fastfetch')
    if ff and os.path.isfile(ff):
        return os.path.dirname(ff)
    pkg_root = os.path.join(os.environ.get('LOCALAPPDATA', ''), 'Microsoft', 'WinGet', 'Packages')
    if os.path.isdir(pkg_root):
        for name in os.listdir(pkg_root):
            if name.lower().startswith('fastfetch-cli.fastfetch'):
                cand = os.path.join(pkg_root, name)
                if os.path.isfile(os.path.join(cand, 'fastfetch.exe')):
                    return cand
    return None


def find_ohmyposh():
    # Prefer the real binary inside WindowsApps over the 0-byte app execution alias stub.
    try:
        out = subprocess.check_output(
            ['powershell', '-NoProfile', '-Command', '(Get-AppxPackage *ohmyposh* | Select-Object -First 1).InstallLocation'],
            text=True, stderr=subprocess.DEVNULL
        ).strip()
        if out:
            exe = os.path.join(out, 'oh-my-posh.exe')
            if os.path.isfile(exe):
                return exe
    except Exception:
        pass
    omp = shutil.which('oh-my-posh')
    if omp and os.path.isfile(omp) and os.path.getsize(omp) > 100000:
        return omp
    return None


def run():
    agent_match = re.search(r'APP_VERSION:\s*str\s*=\s*"([^"]+)"', io.open('agent.blood', encoding='utf-8').read())
    version = agent_match.group(1) if agent_match else re.search(r'version: "([^"]+)"', io.open('package.blood', encoding='utf-8').read()).group(1)
    blood = os.path.join(os.environ['LOCALAPPDATA'], 'Programs', 'Blood', 'bin', 'blood.exe')
    folder = os.path.join('dist', 'yuukii')
    shutil.rmtree('dist', ignore_errors=True)
    os.makedirs(folder, exist_ok=True)
    exe = os.path.abspath(os.path.join(folder, 'yuukii.exe'))
    subprocess.run([blood, 'build', 'yuukii.main', '--release', '-o', exe], check=True)
    for extra in os.listdir(folder):
        if extra != 'yuukii.exe':
            os.remove(os.path.join(folder, extra))
    add_icon(exe, 'docs/brand/yuukii.ico')
    no_console(exe)
    # Microsoft lets an app carry this runtime file beside it; a new PC does not have it.
    shutil.copy(os.path.join(os.environ['SystemRoot'], 'System32', 'vcruntime140.dll'), folder)
    # Bundle fastfetch (+ lua55.dll) and oh-my-posh so Yuukii works out of the box on a fresh PC.
    ff_dir = find_fastfetch_dir()
    if ff_dir:
        for fn in ('fastfetch.exe', 'lua55.dll'):
            src = os.path.join(ff_dir, fn)
            if os.path.isfile(src):
                shutil.copy(src, folder)
    else:
        print('warning: fastfetch not found; skipped bundling')
    omp = find_ohmyposh()
    if omp:
        shutil.copy(omp, os.path.join(folder, 'oh-my-posh.exe'))
    else:
        print('warning: oh-my-posh not found; skipped bundling')
    io.open(os.path.join(folder, 'README.txt'), 'w', encoding='utf-8', newline='\r\n').write(README.format(version=version))
    out = os.path.join('dist', f'yuukii-{version}-win64.zip')
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
        for name in sorted(os.listdir(folder)):
            z.write(os.path.join(folder, name), f'yuukii/{name}')
    print(out, os.path.getsize(out))


if __name__ == '__main__':
    run()
