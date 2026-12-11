#!/usr/bin/env python3
"""
cmake_to_mingw.py  —  Convert a CMakeLists.txt to a mingw32-make Makefile
Usage:
    python cmake_to_mingw.py                        # reads CMakeLists.txt in cwd
    python cmake_to_mingw.py path/to/CMakeLists.txt
    python cmake_to_mingw.py CMakeLists.txt -o MyMakefile
    python cmake_to_mingw.py CMakeLists.txt --arch 32
"""

import re
import os
import sys
import argparse
from pathlib import Path


# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

def strip_comments(text: str) -> str:
    result = []
    for line in text.splitlines():
        cleaned = re.sub(r'(?<!\\)#.*$', '', line)
        result.append(cleaned)
    return '\n'.join(result)


def join_continuations(text: str) -> str:
    """Collapse multi-line CMake commands into one line each."""
    result = []
    depth = 0
    buf = ''
    for char in text:
        if char == '(':
            depth += 1
            buf += char
        elif char == ')':
            depth -= 1
            buf += char
            if depth == 0:
                result.append(buf.strip())
                buf = ''
        elif char == '\n' and depth > 0:
            buf += ' '
        else:
            if depth == 0 and char == '\n' and buf.strip():
                result.append(buf.strip())
                buf = ''
            else:
                buf += char
    if buf.strip():
        result.append(buf.strip())
    return '\n'.join(result)


def parse_cmake_call(line: str):
    m = re.match(r'(\w+)\s*\((.*)\)\s*$', line, re.DOTALL)
    if not m:
        return None
    cmd = m.group(1).lower()
    raw_args = m.group(2).strip()
    args = re.findall(r'"[^"]*"|\S+', raw_args)
    args = [a.strip('"') for a in args]
    return cmd, args


def is_project_path(path: str, project_root: str) -> bool:
    try:
        Path(path).resolve().relative_to(Path(project_root).resolve())
        return True
    except ValueError:
        return False


def make_relative(path: str, project_root: str) -> str:
    try:
        rel = Path(path).resolve().relative_to(Path(project_root).resolve())
        return str(rel).replace('\\', '/')
    except ValueError:
        return path.replace('\\', '/')


def looks_like_directory(path: str) -> bool:
    """
    Return True if this token looks like a bare directory path rather than
    a library name or linker flag.
    Heuristic: contains a path separator AND has no recognised lib extension.
    """
    p = path.replace('\\', '/')
    if not ('/' in p or p.startswith('-')):
        return False                        # bare name like "wxbase33u" — not a dir
    lib_exts = ('.a', '.lib', '.so', '.dll', '.dylib')
    if any(p.lower().endswith(e) for e in lib_exts):
        return False                        # it's a file path — keep it
    return True                             # path with no lib extension → directory


# ---------------------------------------------------------------------------
# Parser
# ---------------------------------------------------------------------------

class CMakeParser:

    def __init__(self, arch: int = 64, project_root: str = '.'):
        self.arch = arch
        self.project_root = str(Path(project_root).resolve()).replace('\\', '/')
        self.variables: dict = {}       # name -> list[str]
        self.project_name = 'project'
        self.include_dirs: list = []
        self.source_files: list = []
        self.link_dirs: list = []
        self.link_libs: list = []       # raw entries from target_link_libraries
        self.wx_components: list = []
        self.wx_version = '33u'
        self.is_win32_app = False
        self.exe_name = ''

    # ---- variable store ---------------------------------------------------

    def _set_var(self, name: str, items: list):
        self.variables[name] = items

    def _get_var_items(self, name: str) -> list:
        return self.variables.get(name, [])

    def _get_var_str(self, name: str, default: str = '') -> str:
        items = self._get_var_items(name)
        return items[0] if items else default

    # ---- expansion --------------------------------------------------------

    def expand_token(self, token: str) -> list:
        """Expand ${VAR} — returns a LIST (a variable may hold multiple values)."""
        full_match = re.fullmatch(r'\$\{([^}]+)\}', token)
        if full_match:
            items = self._get_var_items(full_match.group(1))
            return items if items else [token]

        def sub(m):
            items = self._get_var_items(m.group(1))
            return items[0] if items else m.group(0)

        result = re.sub(r'\$\{([^}]+)\}', sub, token)
        result = re.sub(r'\$ENV\{([^}]+)\}',
                        lambda m: os.environ.get(m.group(1), ''), result)
        return [result.replace('\\', '/')]

    def expand_args(self, args: list) -> list:
        result = []
        for a in args:
            result.extend(self.expand_token(a))
        return result

    # ---- parse ------------------------------------------------------------

    def parse(self, text: str):
        text = strip_comments(text)
        text = join_continuations(text)
        for line in text.splitlines():
            line = line.strip()
            if not line:
                continue
            parsed = parse_cmake_call(line)
            if parsed is None:
                continue
            self._dispatch(*parsed)

    def _dispatch(self, cmd: str, args: list):
        {
            'project':                 self._handle_project,
            'set':                     self._handle_set,
            'include_directories':     self._handle_include_directories,
            'add_executable':          self._handle_add_executable,
            'target_link_libraries':   self._handle_target_link_libraries,
            'target_link_directories': self._handle_target_link_directories,
            'find_package':            self._handle_find_package,
            'include':                 lambda a: None,
        }.get(cmd, lambda a: None)(args)

    # ---- handlers ---------------------------------------------------------

    def _handle_project(self, args):
        if args:
            self.project_name = args[0]
            self.exe_name = args[0]
            self._set_var('PROJECT_NAME', [args[0]])

    def _handle_set(self, args):
        if not args:
            return
        name = args[0]
        values = self.expand_args(args[1:])
        flat = []
        for v in values:
            flat.extend([x.strip() for x in v.split(';') if x.strip()])
        self._set_var(name, flat)

    def _handle_include_directories(self, args):
        skip = {'BEFORE', 'AFTER', 'SYSTEM'}
        for item in self.expand_args(args):
            if item and item not in skip:
                self.include_dirs.append(item)

    def _handle_add_executable(self, args):
        if not args:
            return
        self.exe_name = args[0]
        skip = {'WIN32', 'MACOSX_BUNDLE', 'EXCLUDE_FROM_ALL'}
        if 'WIN32' in args:
            self.is_win32_app = True
        for item in self.expand_args(args[1:]):
            if item not in skip:
                self.source_files.append(item)

    def _handle_target_link_libraries(self, args):
        skip = {'PRIVATE', 'PUBLIC', 'INTERFACE'}
        for item in self.expand_args(args[1:]):
            if item not in skip:
                self.link_libs.append(item)

    def _handle_target_link_directories(self, args):
        skip = {'PRIVATE', 'PUBLIC', 'INTERFACE'}
        for item in self.expand_args(args[1:]):
            if item not in skip:
                self.link_dirs.append(item)

    def _handle_find_package(self, args):
        if not args:
            return
        if args[0].lower() == 'wxwidgets':
            skip = {'REQUIRED', 'COMPONENTS', 'OPTIONAL_COMPONENTS', 'wxWidgets'}
            self.wx_components = [a for a in args[1:] if a not in skip]

    # ---- wx helpers -------------------------------------------------------

    def _detect_wx_version(self) -> str:
        lib_dir = self._get_var_str('wxWidgets_LIB_DIR')
        m = re.search(r'(\d{2}u)', lib_dir)
        if m:
            return m.group(1)
        for lib in self.link_libs:
            m = re.search(r'wxbase(\d+u)', lib)
            if m:
                return m.group(1)
        return '33u'

    def _wx_lib_flags(self) -> list:
        ver = self._detect_wx_version()
        self.wx_version = ver
        comp_map = {
            'core':      f'wxmsw{ver}_core',
            'base':      f'wxbase{ver}',
            'net':       f'wxbase{ver}_net',
            'adv':       f'wxmsw{ver}_adv',
            'html':      f'wxmsw{ver}_html',
            'gl':        f'wxmsw{ver}_gl',
            'aui':       f'wxmsw{ver}_aui',
            'stc':       f'wxmsw{ver}_stc',
            'xml':       f'wxbase{ver}_xml',
            'xrc':       f'wxmsw{ver}_xrc',
            'media':     f'wxmsw{ver}_media',
            'ribbon':    f'wxmsw{ver}_ribbon',
            'richtext':  f'wxmsw{ver}_richtext',
            'propgrid':  f'wxmsw{ver}_propgrid',
        }
        flags = []
        for comp in self.wx_components:
            lib = comp_map.get(comp.lower())
            if lib:
                flags.append(f'-l{lib}')
   #     flags += [f'-lwxpng{ver}', f'-lwxzlib{ver}']
        return flags

    # ---- source helpers ---------------------------------------------------

    def _classify_sources(self):
        cpp, rc = [], []
        for f in self.source_files:
            ext = Path(f).suffix.lower()
            if ext == '.rc':
                rc.append(f)
            elif ext in ('.cpp', '.cxx', '.cc', '.c'):
                cpp.append(f)
        return cpp, rc

    def _src_path(self, src: str) -> str:
        if is_project_path(src, self.project_root):
            rel = make_relative(src, self.project_root)
            return rel or '.'
        return src.replace('\\', '/')

    # ---- library processing -----------------------------------------------

    def _process_link_libs(self, wx_lib_dir: str):
        """
        Walk self.link_libs and produce:
          extra_ldirs  — additional -L directories extracted from full paths
          extra_libs   — properly formatted -l / path entries

        Rules:
          1. Skip anything that looks like a bare directory (no lib extension).
          2. Skip wx libs — already handled by _wx_lib_flags().
          3. Full path to .a / .lib  →  extract -Ldir  +  -lname
             (but only if the lib name maps cleanly; otherwise keep full path).
          4. Bare name like "curl"   →  -lcurl
          5. Already has -l prefix   →  keep as-is.
        """
        extra_ldirs = []
        extra_libs  = []
        seen_dirs   = set()

        for raw in self.link_libs:
            lib = raw.replace('\\', '/')

            # --- skip bare directory paths (e.g. wxWidgets_LIBRARIES set to a dir)
            if looks_like_directory(lib):
                continue

            # --- skip wx libs — covered by _wx_lib_flags()
            if re.search(r'wx(msw|base|png|zlib)', lib, re.I):
                continue

            # --- already a -l flag
            if lib.startswith('-l'):
                extra_libs.append(lib)
                continue

            # --- full path to a library file (.a / .lib / .dll.a)
            if '/' in lib and any(lib.lower().endswith(e)
                                   for e in ('.a', '.lib', '.dll.a')):
                p    = Path(lib)
                ldir = str(p.parent).replace('\\', '/')
                stem = p.stem                          # e.g. "libcurl.dll" or "libmysql"

                # Strip leading "lib" to get the -l name
                lname = re.sub(r'^lib', '', stem, flags=re.I)
                # Remove any trailing ".dll" left in stem (e.g. "libcurl.dll" → "curl")
                lname = re.sub(r'\.dll$', '', lname, flags=re.I)

                if ldir not in seen_dirs and ldir != wx_lib_dir:
                    seen_dirs.add(ldir)
                    extra_ldirs.append(ldir)

                # Use -l<name> if it looks clean, otherwise keep full path
                if re.match(r'^[\w\-\.]+$', lname):
                    extra_libs.append(f'-l{lname}')
                else:
                    extra_libs.append(lib)
                continue

            # --- bare name (no path, no -l prefix)
            extra_libs.append(f'-l{lib}')

        return extra_ldirs, extra_libs

    # ---- Makefile generation ----------------------------------------------

    def generate_makefile(self) -> str:
        cpp_srcs, rc_srcs = self._classify_sources()
        root = self.project_root

        wx_root    = self._get_var_str('wxWidgets_ROOT_DIR')
        wx_lib_dir = self._get_var_str('wxWidgets_LIB_DIR')
        wx_inc_dir = self._get_var_str('wxWidgets_INCLUDE_DIRS',
                     self._get_var_str('wxWidgets_INCLUDE_DIR'))
        wx_cfg     = self._get_var_str('wxWidgets_CONFIGURATION', 'mswu')

        if self.arch == 64:
            arch_flag   = '-m64'
            windres_fmt = 'pe-x86-64'
            wx_lib_dir  = wx_lib_dir or f'{wx_root}/lib/gcc_x64_dll'
        else:
            arch_flag   = '-m32'
            windres_fmt = 'pe-i386'
            wx_lib_dir  = (wx_lib_dir.replace('x64_', '')
                           if wx_lib_dir else f'{wx_root}/lib/gcc_dll')

        # ---- includes -----------------------------------------------------
        setup_inc = f'{wx_lib_dir}/{wx_cfg}'
        seen_incs = set()
        all_incs  = []

        def add_inc(d):
            if d and d not in seen_incs:
                seen_incs.add(d)
                all_incs.append(d)

        add_inc(setup_inc)                          # 1. wx MinGW setup.h — MUST be first
        if wx_inc_dir:
            add_inc(wx_inc_dir)                     # 2. wx main headers
        for d in ['.', 'include', 'src']:           # 3. project-local defaults
            add_inc(d)
        for raw in self.include_dirs:               # 4. from CMakeLists
            if 'msvc' in raw.lower():
                continue
            if raw in (wx_inc_dir, setup_inc):
                continue
            if is_project_path(raw, root):
                add_inc(make_relative(raw, root) or '.')
            else:
                add_inc(raw)

        inc_flags = ' \\\n    '.join(f'-I{d}' for d in all_incs)

        # ---- libraries & link dirs ----------------------------------------
        wx_flags              = self._wx_lib_flags()
        extra_ldirs, extra_libs = self._process_link_libs(wx_lib_dir)

        # Merge all -L dirs: wx first, then extra (from target_link_directories
        # and from full-path libs)
        seen_ldirs = set()
        all_ldirs  = []

        def add_ldir(d):
            if d and d not in seen_ldirs:
                seen_ldirs.add(d)
                all_ldirs.append(d)

        add_ldir(wx_lib_dir)
        for d in self.link_dirs:
            add_ldir(d)
        for d in extra_ldirs:
            add_ldir(d)

        ldir_flags = ' \\\n               '.join(f'-L{d}' for d in all_ldirs)

        win_libs = [
            '-loleaut32', '-lole32', '-luuid', '-lwinspool',
            '-lwinmm', '-lshell32', '-lcomctl32',
            '-lcomdlg32', '-ladvapi32', '-lwsock32', '-lgdi32',
        ]
        all_libs = wx_flags + extra_libs + win_libs
        libs_str = ' \\\n    '.join(all_libs)

        # ---- objects & compile rules --------------------------------------
        def obj_name(src):
            return f'$(OBJ_DIR)/{Path(src).stem}.o'

        all_objs = [obj_name(s) for s in cpp_srcs] + \
                   [obj_name(s) for s in rc_srcs]
        objs_str = ' \\\n    '.join(all_objs)

        compile_rules = []
        for src in cpp_srcs:
            compile_rules.append(
                f'{obj_name(src)}: {self._src_path(src)}\n'
                f'\t$(CXX) $(CXXFLAGS) -c $< -o $@'
            )
        for src in rc_srcs:
            compile_rules.append(
                f'{obj_name(src)}: {self._src_path(src)}\n'
                f'\t$(WINDRES) \\\n'
                f'\t    -I$(WX_INC_DIR) \\\n'
                f'\t    -I$(WX_LIB_DIR)/$(WX_CFG) \\\n'
                f'\t    -i $< \\\n'
                f'\t    -o $@ \\\n'
                f'\t    -F {windres_fmt}'
            )

        compile_rules_str = '\n\n'.join(compile_rules)

        mwindows = '-mwindows' if self.is_win32_app else ''
        ldflags  = ' '.join(p for p in [ldir_flags, arch_flag, mwindows] if p)
        wx_def   = '-DWXUSINGDLL -DwxUSE_UNICODE -D__WXMSW__'

        return f"""\
# =============================================================
#  Makefile for {self.exe_name}  —  MinGW-w64 / mingw32-make
#  Generated by cmake_to_mingw.py
#  Usage:
#    mingw32-make          — build
#    mingw32-make clean    — remove build artefacts
# =============================================================

# --- Project -------------------------------------------------
PROJECT      = {self.exe_name}

# --- Compiler ------------------------------------------------
CXX          = g++
CC           = gcc
WINDRES      = windres

# --- wxWidgets paths -----------------------------------------
WX_ROOT      = {wx_root}
WX_LIB_DIR   = {wx_lib_dir}
WX_INC_DIR   = {wx_inc_dir}
WX_CFG       = {wx_cfg}

# --- Build dirs ----------------------------------------------
OBJ_DIR      = obj

# --- Includes ------------------------------------------------
#   NOTE: wx setup.h dir MUST come before WX_INC_DIR
INCLUDES     = \\
    {inc_flags}

# --- wxWidgets compile defines -------------------------------
WX_CXXFLAGS  = {wx_def}

# --- Compiler flags ------------------------------------------
CXXFLAGS     = -Wall -O2 -std=c++17 {arch_flag} $(INCLUDES) $(WX_CXXFLAGS)

# --- Linker flags  (-L dirs extracted from full lib paths) ---
LDFLAGS      = {ldflags}

# --- Libraries -----------------------------------------------
#   Order: wx → project libs → Windows system libs
LIBS         = \\
    {libs_str}

# --- Object files --------------------------------------------
OBJS = \\
    {objs_str}

# --- Output --------------------------------------------------
TARGET       = $(PROJECT).exe

# =============================================================
#  Rules
# =============================================================
.PHONY: all clean

all: $(OBJ_DIR) $(TARGET)

# Link
$(TARGET): $(OBJS)
\t$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS)
\t@echo.
\t@echo Build successful: $@

# --- Compile rules -------------------------------------------
{compile_rules_str}

# Create obj directory
$(OBJ_DIR):
\tif not exist $(OBJ_DIR) mkdir $(OBJ_DIR)

# Clean
clean:
\tif exist $(OBJ_DIR) rmdir /S /Q $(OBJ_DIR)
\tif exist $(TARGET)  del /Q $(TARGET)
\t@echo Cleaned.
"""


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(
        description='Convert CMakeLists.txt to a mingw32-make Makefile')
    parser.add_argument('cmake_file', nargs='?', default='CMakeLists.txt',
                        help='Path to CMakeLists.txt (default: ./CMakeLists.txt)')
    parser.add_argument('-o', '--output', default='Makefile',
                        help='Output Makefile name (default: Makefile)')
    parser.add_argument('--arch', type=int, choices=[32, 64], default=64,
                        help='Target architecture: 32 or 64 (default: 64)')
    args = parser.parse_args()

    cmake_path = Path(args.cmake_file)
    if not cmake_path.exists():
        print(f'ERROR: {cmake_path} not found.', file=sys.stderr)
        sys.exit(1)

    text = cmake_path.read_text(encoding='utf-8', errors='replace')
    project_root = str(cmake_path.parent.resolve()).replace('\\', '/')

    p = CMakeParser(arch=args.arch, project_root=project_root)
    p._set_var('PROJECT_SOURCE_DIR',       [project_root])
    p._set_var('CMAKE_CURRENT_SOURCE_DIR', [project_root])
    p._set_var('CMAKE_SOURCE_DIR',         [project_root])

    p.parse(text)

    out_path = Path(args.output)
    out_path.write_text(p.generate_makefile(), encoding='utf-8')

    cpp_c, rc_c = p._classify_sources()
    print(f'Written : {out_path}')
    print(f'Target  : {p.exe_name}.exe  ({args.arch}-bit)')
    print(f'Sources : {len(p.source_files)} file(s) — {len(cpp_c)} cpp, {len(rc_c)} rc')
    print(f'Libs    : {len(p.link_libs)} raw entries processed')


if __name__ == '__main__':
    main()
