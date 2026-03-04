#!/usr/bin/env python3
"""
add_syscall.py — Safe xv6 syscall injector

Usage:
  python3 add_syscall.py "int foo(int x)" [logic_file.c] [--add-k] [--dry-run]
"""

import sys
import re
import os
import shutil

# ============================================================
# COLORS
# ============================================================

class C:
    RED = "\033[91m"
    GREEN = "\033[92m"
    YELLOW = "\033[93m"
    CYAN = "\033[96m"
    MAG = "\033[95m"
    BOLD = "\033[1m"
    RESET = "\033[0m"

def log(tag, msg, color):
    print(f"{color}[{tag}]{C.RESET} {msg}")

def info(m): log("INFO", m, C.CYAN)
def warn(m): log("WARN", m, C.YELLOW)
def error(m): log("ERR", m, C.RED)
def ok(m): log("OK", m, C.GREEN)
def step(m): log("STEP", m, C.MAG)

# ============================================================
# PATHS
# ============================================================

PATHS = {
    "syscall_h":  "kernel/syscall.h",
    "syscall_c":  "kernel/syscall.c",
    "sysproc_c":  "kernel/sysproc.c",
    "defs_h":     "kernel/defs.h",
    "usys_pl":    "user/usys.pl",
    "user_h":     "user/user.h",
}

# ============================================================
# HELP
# ============================================================

def print_help():
    print(f"""{C.BOLD}add_syscall.py{C.RESET}

{C.CYAN}Usage:{C.RESET}
  python3 add_syscall.py "int foo(int x)" [logic_file.c] [--add-k] [--dry-run]

{C.CYAN}Options:{C.RESET}
  --add-k     Generate kernel wrapper + k<name> stub
  --dry-run   Preview only, do not modify files
""")

# ============================================================
# UTILITIES
# ============================================================

def require_xv6_root():
    missing = [p for p in PATHS.values() if not os.path.exists(p)]
    if missing:
        error("Not in xv6 root directory.")
        for m in missing:
            print("  missing:", m)
        sys.exit(1)

def parse_signature(sig):
    pattern = r"^\s*([\w\s\*]+?)\s+(\w+)\s*\((.*?)\)\s*$"
    m = re.match(pattern, sig)
    if not m:
        return None
    ret, name, raw = m.groups()
    args = []

    raw = raw.strip()
    if raw and raw != "void":
        for arg in raw.split(","):
            arg = arg.strip()
            parts = arg.split()
            var = parts[-1].strip("*")
            typ = " ".join(parts[:-1]) + ("*" * parts[-1].count("*"))
            args.append((typ.strip(), var))
    return ret.strip(), name, args

def read_lines(path):
    with open(path) as f:
        return f.readlines()

def write_lines(path, lines):
    with open(path, "w") as f:
        f.writelines(lines)

def backup(path):
    shutil.copy2(path, path + ".bak")

def already_contains(path, needle):
    return needle in "".join(read_lines(path))

def next_syscall_index():
    content = "".join(read_lines(PATHS["syscall_h"]))
    nums = [int(m.group(1)) for m in re.finditer(r"SYS_\w+\s+(\d+)", content)]
    return max(nums) + 1 if nums else 1

# ============================================================
# INSERT HELPERS
# ============================================================

def insert_after_last_match(lines, prefix, new_line):
    idx = max((i for i, l in enumerate(lines) if l.startswith(prefix)), default=-1)
    insert_at = idx + 1
    lines.insert(insert_at, new_line)
    return insert_at + 1  # 1-based

def insert_before_token(lines, token, new_line):
    for i, l in enumerate(lines):
        if token in l:
            lines.insert(i, new_line)
            return i + 1
    return None

def insert_after_includes(lines, block_lines):
    idx = 0
    for i, l in enumerate(lines):
        if l.startswith("#include"):
            idx = i + 1
    for line in reversed(block_lines):
        lines.insert(idx, line)
    return idx + 1

# ============================================================
# MAIN
# ============================================================

def main():
    if len(sys.argv) < 2:
        print_help()
        sys.exit(0)

    require_xv6_root()

    signature = sys.argv[1]
    add_k = "--add-k" in sys.argv
    dry = "--dry-run" in sys.argv

    logic_file = "sysproc.c"
    for arg in sys.argv[2:]:
        if arg.endswith(".c"):
            logic_file = arg

    parsed = parse_signature(signature)
    if not parsed:
        error("Invalid function signature.")
        sys.exit(1)

    ret, name, args = parsed
    idx = next_syscall_index()

    step(f"Preparing syscall '{name}' (index {idx})")

    planned = []
    summary = []

    # --------------------------------------------------------
    # syscall.h
    # --------------------------------------------------------

    define_line = f"#define SYS_{name} {idx}\n"

    if already_contains(PATHS["syscall_h"], define_line):
        warn("SYS define already exists — skipping.")
    else:
        planned.append(f"Append '{define_line.strip()}' to kernel/syscall.h")

    # --------------------------------------------------------
    # syscall.c duplicate check
    # --------------------------------------------------------

    if already_contains(PATHS["syscall_c"], f"sys_{name}"):
        error("syscall already appears in syscall.c — aborting.")
        sys.exit(1)

    planned.append("Add extern declaration to kernel/syscall.c")
    planned.append("Add dispatch table entry to kernel/syscall.c")
    planned.append("Add entry to user/usys.pl")
    planned.append("Add prototype to user/user.h")

    if add_k:
        planned.append(f"Add sys_{name} wrapper to kernel/sysproc.c")
        planned.append(f"Add k{name} stub to kernel/{logic_file}")
        planned.append("Add prototype to kernel/defs.h")
    else:
        planned.append(f"Add sys_{name} stub to kernel/{logic_file}")

    print(f"\n{C.BOLD}Planned changes:{C.RESET}")
    for p in planned:
        print("  •", p)

    if dry:
        warn("Dry run — no files modified.")
        sys.exit(0)

    confirm = input("\nApply changes? [y/N] ").lower()
    if confirm != "y":
        warn("Aborted.")
        sys.exit(0)

    try:
        # ---------------- syscall.h ----------------
        lines = read_lines(PATHS["syscall_h"])
        if not already_contains(PATHS["syscall_h"], define_line):
            backup(PATHS["syscall_h"])
            lines.append(define_line)
            write_lines(PATHS["syscall_h"], lines)
            summary.append(f"{PATHS['syscall_h']}:{len(lines)}")

        # ---------------- syscall.c ----------------
        backup(PATHS["syscall_c"])
        lines = read_lines(PATHS["syscall_c"])

        line1 = insert_after_last_match(
            lines,
            "extern uint64 sys_",
            f"extern uint64 sys_{name}(void);\n"
        )
        summary.append(f"{PATHS['syscall_c']}:{line1}")

        line2 = insert_before_token(
            lines,
            "};",
            f"[SYS_{name}]   sys_{name},\n"
        )
        summary.append(f"{PATHS['syscall_c']}:{line2}")

        write_lines(PATHS["syscall_c"], lines)

        # ---------------- usys.pl ----------------
        backup(PATHS["usys_pl"])
        with open(PATHS["usys_pl"], "a") as f:
            f.write(f'entry("{name}");\n')
        summary.append(f"{PATHS['usys_pl']}:(end)")

        # ---------------- user.h ----------------
        backup(PATHS["user_h"])
        lines = read_lines(PATHS["user_h"])
        insert_at = len(lines)
        lines.insert(insert_at, f"{signature};\n")
        write_lines(PATHS["user_h"], lines)
        summary.append(f"{PATHS['user_h']}:{insert_at+1}")

        ok("Syscall added successfully.")

    except Exception as e:
        error("Failure detected. Restoring backups...")
        for p in PATHS.values():
            if os.path.exists(p + ".bak"):
                shutil.move(p + ".bak", p)
        raise e

    print(f"\n{C.BOLD}File changes:{C.RESET}")
    for s in summary:
        print("  ", s)

# ============================================================

if __name__ == "__main__":
    main()
