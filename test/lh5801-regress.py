#!/usr/bin/env python3
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Copyright (C) 2026 Lionel Tchernatinsky (lionel@tchernatins.ky)
#
"""Run SDCC regression cases on ucsim_lh5801 and write a report.

The simulator is ucsim5801's ucsim_lh5801 (the Sail model of this
repository), next to it:
../ucsim5801/build/src/sims/lh5801.src/ucsim_lh5801, or --ucsim PATH. It is
passed to the regression makefile as EMU, so the uCsim of the SDCC tree is
not used. The compiler, tools and cases still come from the SDCC tree in
../../CCLH5801 ($LH5801_SDCC_ROOT to change it).

By default it uses the built regression makefile in
git-mirror/build/support/regression: each case is compiled, linked, and
executed with ports/lh5801/uCsim.cmd, and the script classifies
results/lh5801/<stem>.out.

--compiler and --testdb each take "ours" (git-mirror) or "vendor"
(vendor/sdcc-pc1500/sdcc). The test database supplies the test cases
(tests/, gte/, qct/, tcc/). The compiler supplies sdcc, the assembler,
linker, runtime library, its own ports/lh5801 harness (uCsim for ours,
pc1500sim for the vendor) and its own copy of the test framework (fwk/),
whose header has compiler-specific keyword definitions. Any pair other than ours/ours, or any run with
--workdir, builds in its own directory under build/regression-work/ so that no
object is shared between compilers.

Examples (from the root of sail5801; "make regress" runs the first):
  test/lh5801-regress.py --smoke
  test/lh5801-regress.py --limit 40 --timeout 20
  test/lh5801-regress.py while declafterstmt tst_abs
  test/lh5801-regress.py --all --jobs 4 --timeout 30
  test/lh5801-regress.py --all --max-errors 100
  test/lh5801-regress.py --compiler vendor --testdb ours --check

The run stops after --max-errors results that are not passes. The
report covers the cases that finished. --max-errors 0 runs the whole
selection.
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

# This file is test/lh5801-regress.py of sail5801. Reports and work
# directories go to sail5801's build/ (ignored by git, removed by make clean).
REPO = Path(__file__).resolve().parent.parent
ROOT = REPO / "build"
# The SDCC tree: compiler, assembler, linker, regression cases and the vendor
# tools. Only the simulator comes from ucsim5801, next to this repository.
SDCC_ROOT = Path(os.environ.get("LH5801_SDCC_ROOT") or REPO.parent.parent / "CCLH5801").resolve()
UCSIM_DEFAULT = REPO.parent / "ucsim5801" / "build" / "src" / "sims" / "lh5801.src" / "ucsim_lh5801"
# name -> (source tree, build tree)
TREES = {
    "ours": (SDCC_ROOT / "git-mirror", SDCC_ROOT / "git-mirror" / "build"),
    "vendor": (SDCC_ROOT / "vendor" / "sdcc-pc1500" / "sdcc",
               SDCC_ROOT / "vendor" / "sdcc-pc1500" / "sdcc"),
}
HARNESS = {"ours": "ucsim", "vendor": "pc1500sim"}
BINEXT = {"ucsim": ".ihx", "pc1500sim": ".bin"}
WORK_ROOT = ROOT / "regression-work"
PC1500EMU = SDCC_ROOT / "vendor" / "pc1500emu"
PC1500SIM_DIR = WORK_ROOT / "pc1500sim"
PC1500SIM_DEFAULT = PC1500SIM_DIR / "build" / "pc1500sim"
# Headless build of the vendor simulator: only the CPU library and
# tools/sim, so it needs neither SDL nor the emulator's front end.
PC1500SIM_CMAKE = """# Headless pc1500sim only (no SDL): the vendor regression harness's simulator.
# Written by lh5801-regress.py.
cmake_minimum_required(VERSION 3.16)
project(pc1500sim_only CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(EMU {emu})
add_subdirectory(${{EMU}}/src/cpu cpu)
add_executable(pc1500sim ${{EMU}}/tools/sim/sim.cpp)
target_link_libraries(pc1500sim PRIVATE lh5801cpu)
"""
ROM_AREAS = {"_CODE", "CODE", "CONST", "HOME", "GSINIT", "GSFINAL", "INITIALIZER", "CABS"}

# Set by configure().
REGRESS = TREES["ours"][1] / "support" / "regression"
MAKE_LIST = REGRESS / "cases" / "MakeList"
RESULTS = REGRESS / "results" / "lh5801"
GEN = REGRESS / "gen" / "lh5801"
REPORT_DIR = ROOT / "regression-report"
CELL = {}

SMOKE = [
    "tst__minimal",
    "tst_version",
    "tst_bug1503067",
    "tst_bug-2842",
    "tst_declafterstmt",
    "tst_constmodifiers",
    "tst_bug-4102",
    "tst_while",
]

SUMMARY_RE = re.compile(
    r"^--- Summary:\s*([^/\s]+)/([^/\s]+)/([^:\s]+)\s*:\s*(.*)$",
    re.M,
)
STOP_RE = re.compile(r"^Stop at .*$", re.M)
FAIL_LINE_RE = re.compile(r"^--- FAIL:.*$", re.M)
DIAG_RE = re.compile(
    r"unimplemented|\berror\b|Undefined Global|undefined symbol|No definition of area|simulation killed|Invalid instruction|unknown instruction",
    re.I,
)


def gmake():
    for candidate in ("/opt/homebrew/bin/gmake", "gmake", "make"):
        path = candidate if candidate.startswith("/") else None
        if path and Path(path).is_file():
            return path
        found = shutil_which(candidate)
        if found:
            return found
    sys.exit("gmake not found")


def shutil_which(name):
    for directory in os.environ.get("PATH", "").split(os.pathsep):
        candidate = Path(directory) / name
        if candidate.is_file() and os.access(candidate, os.X_OK):
            return str(candidate)
    return None


def load_make_vars(path):
    variables = {}
    for raw in path.read_text(errors="replace").splitlines():
        line = raw.split("#", 1)[0].strip()
        if not line or "=" not in line:
            continue
        if "+=" in line:
            name, value = line.split("+=", 1)
            assign = "+="
        else:
            name, value = line.split("=", 1)
            assign = "="
        name = name.strip()
        expanded = []
        for part in value.split():
            match = re.fullmatch(r"\$\((\w+)\)", part)
            if match:
                expanded.extend(variables.get(match.group(1), []))
            else:
                expanded.append(part)
        if assign == "=":
            variables[name] = expanded
        else:
            variables.setdefault(name, []).extend(expanded)
    return variables


def stem_from_name(name, known):
    text = name.strip()
    if text.endswith(".c"):
        text = text[:-2]
    if text in known:
        return text
    prefixed = "tst_" + text
    if prefixed in known:
        return prefixed
    if ("tst_" + text) not in known and text.startswith("_"):
        alt = "tst_" + text
        if alt in known:
            return alt
    return text


def emu_args():
    """make arguments that run ucsim5801's simulator instead of the SDCC
    tree's (ports/lh5801/spec.mk sets EMU; the command line overrides it)."""
    if CELL.get("harness") == "ucsim":
        return [f"EMU={CELL['sim']}"]
    return []


def make_var(make, name):
    """Value of a make variable as the regression Makefile resolves it in
    this work directory."""
    out = subprocess.run(
        [make, "-s", "--no-print-directory", "-C", str(REGRESS),
         "--eval", "print-%: ; @echo $($*)", f"print-{name}", "PORT=lh5801", *emu_args()],
        capture_output=True, text=True,
    )
    return out.stdout.strip()


def port_excludes(make):
    """Stems the regression Makefile skips for this port (EXCLUDE_lh5801 in
    the compiler tree's support/regression/MakeList). Running results/...
    targets directly bypasses that filter, so the script applies it itself."""
    return set(make_var(make, "EXCLUDE_lh5801").split())


def git_rev(path):
    rev = subprocess.run(["git", "-C", str(path), "rev-parse", "--short", "HEAD"],
                         capture_output=True, text=True).stdout.strip()
    dirty = subprocess.run(
        ["git", "-C", str(path), "status", "--porcelain", "--untracked-files=no"],
        capture_output=True, text=True).stdout.strip()
    return rev + (" +local changes" if dirty else "")


def sha1(path):
    return hashlib.sha1(Path(path).read_bytes()).hexdigest()


def write_if_changed(path, text):
    if not path.is_file() or path.read_text() != text:
        path.write_text(text)


def configure(args):
    """Resolve the compiler/test-database pair into directories."""
    global REGRESS, MAKE_LIST, RESULTS, GEN, REPORT_DIR, CELL
    src, build = TREES[args.compiler]
    db_src, db_build = TREES[args.testdb]
    legacy = args.compiler == "ours" and args.testdb == "ours" and not args.workdir
    name = f"{args.compiler}-on-{args.testdb}"
    if legacy:
        REGRESS = build / "support" / "regression"
    else:
        REGRESS = Path(args.workdir).resolve() if args.workdir else WORK_ROOT / name
    MAKE_LIST = REGRESS / "cases" / "MakeList"
    RESULTS = REGRESS / "results" / "lh5801"
    GEN = REGRESS / "gen" / "lh5801"
    if args.report_dir:
        REPORT_DIR = Path(args.report_dir).resolve()
    elif not legacy:
        REPORT_DIR = ROOT / "regression-report" / "dual" / name
    harness = HARNESS[args.compiler]
    sim = Path(args.ucsim or UCSIM_DEFAULT).resolve()
    if harness == "pc1500sim":
        sim = Path(args.pc1500sim or os.environ.get("PC1500SIM") or PC1500SIM_DEFAULT)
        if sim == PC1500SIM_DEFAULT and not sim.exists() and not args.check:
            build_pc1500sim()
    CELL = {
        "name": name,
        "compiler": args.compiler,
        "testdb": args.testdb,
        "legacy": legacy,
        "harness": harness,
        "src": src,
        "build": build,
        "sdcc": build / "src" / "sdcc",
        "sdcc_wrapper": build / "bin" / "sdcc",
        "sim": sim,
        "db": db_src / "support" / "regression",
        "db_cases_makefile": db_build / "support" / "regression" / "cases" / "Makefile",
        "makefile": build / "support" / "regression" / "Makefile",
        "ports": src / "support" / "regression" / "ports",
        "sdccflags": args.sdccflags,
    }


def required_files():
    need = [CELL["sdcc"], CELL["sdcc_wrapper"], CELL["sim"], CELL["makefile"],
            CELL["db_cases_makefile"], CELL["db"] / "MakeList",
            CELL["ports"] / "lh5801" / "spec.mk",
            CELL["build"] / "bin" / "sdaslh5801", CELL["build"] / "bin" / "sdld"]
    if CELL["harness"] == "pc1500sim":
        need.append(CELL["src"] / "support" / "scripts" / "build-lh5801.sh")
    return need


def build_pc1500sim():
    """Build the default vendor simulator under build/regression-work/pc1500sim."""
    src = PC1500SIM_DIR / "src"
    build = PC1500SIM_DIR / "build"
    src.mkdir(parents=True, exist_ok=True)
    (src / "CMakeLists.txt").write_text(PC1500SIM_CMAKE.format(emu=PC1500EMU))
    print(f"building pc1500sim from {PC1500EMU} in {build}", flush=True)
    for command in (["cmake", "-S", str(src), "-B", str(build), "-DCMAKE_BUILD_TYPE=Release"],
                    ["cmake", "--build", str(build), "--target", "pc1500sim", "-j", str(os.cpu_count() or 4)]):
        result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if result.returncode != 0:
            sys.exit(f"pc1500sim build failed: {' '.join(command)}\n{result.stdout[-4000:]}")


def setup_workdir(make):
    """Create a work directory that runs the test database's cases with the
    compiler's own tools and port harness. The configured Makefiles are
    included unchanged; only the directories they point at are overridden."""
    missing = [str(path) for path in required_files() if not path.exists()]
    if missing:
        sys.exit("missing:\n  " + "\n  ".join(missing))
    if CELL["legacy"]:
        return
    REGRESS.mkdir(parents=True, exist_ok=True)
    # Generated case sources depend only on the test database, so both
    # compilers read the same files.
    cases = REGRESS.parent / f"cases-{CELL['testdb']}"
    cases.mkdir(parents=True, exist_ok=True)
    # Each wrapper #includes its test by absolute path, and make keeps an
    # existing wrapper even when srcdir changes. A run from another checkout
    # (a worktree) would leave wrappers that include that checkout's tests,
    # so the folder records where its wrappers came from and is regenerated
    # when that differs.
    stamp = cases / ".generated-from"
    source = f"{CELL['db'] / 'cases'}\n{CELL['db_cases_makefile']}\n"
    if not stamp.is_file() or stamp.read_text() != source:
        for entry in cases.iterdir():
            if entry.is_dir() and not entry.is_symlink():
                shutil.rmtree(entry)
            else:
                entry.unlink()
        stamp.write_text(source)
    write_if_changed(cases / "Makefile", (
        "# written by lh5801-regress.py\n"
        f"override srcdir := {CELL['db'] / 'cases'}\n"
        f"include {CELL['db_cases_makefile']}\n"))
    link = REGRESS / "cases"
    if not link.exists():
        link.symlink_to(cases)
    elif link.resolve() != cases.resolve():
        sys.exit(f"{link} does not point at {cases}")
    lines = [
        "# written by lh5801-regress.py",
        f"override srcdir := {CELL['src'] / 'support' / 'regression'}",
        f"override top_srcdir := {CELL['src']}",
        f"override top_builddir := {CELL['build']}",
        f"override PORTS_DIR := {CELL['ports']}",
    ]
    if CELL["harness"] == "pc1500sim":
        lines.append(f"PC1500SIM := {CELL['sim']}")
    if CELL["testdb"] != CELL["compiler"]:
        # Searched before the compiler tree's own tests directory.
        lines.append(f"SDCCFLAGS += -I{CELL['db'] / 'tests'}")
    lines.append(f"include {CELL['makefile']}")
    if CELL.get("sdccflags"):
        # After the include: appended to everything the makefiles set, so the
        # tests, the framework and the library are all compiled the same way.
        lines.append(f"override SDCCFLAGS += {CELL['sdccflags']}")
    write_if_changed(REGRESS / "Makefile", "\n".join(lines) + "\n")
    subprocess.run([make, "-C", str(cases), f"-j{os.cpu_count() or 4}", "MakeList"],
                   check=True, stdout=subprocess.DEVNULL)


def provenance(make):
    version = subprocess.run([str(CELL["sdcc"]), "--version"],
                             capture_output=True, text=True).stdout.splitlines()
    return {
        "cell": CELL["name"],
        "compiler": CELL["compiler"],
        "testdb": CELL["testdb"],
        "harness": CELL["harness"],
        "sdcc_binary": str(CELL["sdcc"]),
        "sdcc_sha1": sha1(CELL["sdcc"]),
        "sdcc_built": datetime.fromtimestamp(CELL["sdcc"].stat().st_mtime).strftime("%Y-%m-%d %H:%M"),
        "sdcc_version": version[0] if version else "",
        "compiler_rev": git_rev(CELL["src"]),
        "testdb_dir": str(CELL["db"]),
        "testdb_rev": git_rev(TREES[CELL["testdb"]][0]),
        "simulator": str(CELL["sim"]),
        "workdir": str(REGRESS),
        # What make will really run, read back from the Makefile.
        "make_SDCC": make_var(make, "SDCC"),
        "make_EMU": make_var(make, "EMU"),
        "framework": make_var(make, "srcdir") + "/fwk",
        "make_cases": str((REGRESS / "cases").resolve()),
        "make_PORTS_DIR": make_var(make, "PORTS_DIR"),
        "make_BINEXT": make_var(make, "BINEXT"),
    }


def select_stems(args, all_stems):
    known = set(all_stems)
    chosen = []
    if args.smoke:
        chosen.extend(SMOKE)
    if args.cases:
        chosen.extend(stem_from_name(name, known) for name in args.cases)
    if not chosen:
        chosen = list(all_stems)
    if args.prefix:
        chosen = [stem for stem in chosen if stem.startswith(args.prefix)]
    if args.offset:
        chosen = chosen[args.offset:]
    if args.limit is not None:
        chosen = chosen[: args.limit]
    # Keep the first occurrence. Later duplicates in MakeList are the same case.
    seen = set()
    unique = []
    for stem in chosen:
        if stem not in seen:
            seen.add(stem)
            unique.append(stem)
    return unique


def number(text):
    if "x" in text.lower():
        return int(text.lower().replace("0x", "").replace("x", ""), 16)
    return int(text)


def classify(text):
    summary = SUMMARY_RE.search(text)
    failed = tests = cases = None
    detail = ""
    if summary:
        failed = number(summary.group(1))
        tests = number(summary.group(2))
        cases = number(summary.group(3))
        detail = summary.group(4).strip()
    fail_line = FAIL_LINE_RE.search(text)
    stop = STOP_RE.search(text)
    stop_text = stop.group(0).strip() if stop else ""
    lowered = text.lower()
    killed = "simulation killed" in lowered
    if CELL.get("harness") == "pc1500sim":
        # pc1500sim exits 0 only when the program wrote its exit cell or
        # returned; the Makefile adds "simulation killed" for any other exit.
        # It stops with status 3 on HLT, which only runaway code reaches.
        halted = "--- hlt at" in lowered
        stopped = "total time since last reset" in lowered and not killed
    else:
        halted = False
        stopped = "program stopped itself" in lowered

    if "cannot compile" in lowered or (detail.startswith("compile")):
        status = "compile"
    elif halted:
        status = "invalid"
    elif killed or detail.startswith("timeout"):
        status = "timeout"
    elif "invalid instruction" in lowered or "unknown instruction" in lowered:
        status = "invalid"
    elif summary and failed:
        status = "fail"
    elif summary and failed == 0 and stopped:
        status = "pass"
    elif summary and failed == 0:
        status = "nostop"
    elif stopped:
        status = "nostop"
    else:
        status = "other"

    reason = stop_text or (fail_line.group(0).strip() if fail_line else "")
    if summary:
        reason = summary.group(0).strip()
        if stop_text and status != "compile":
            reason = reason + " | " + stop_text
    return {
        "status": status,
        "failed": failed,
        "tests": tests,
        "cases": cases,
        "detail": detail,
        "reason": reason,
    }


WORST_FIRST = ["compile", "timeout", "invalid", "fail", "nostop", "other", "pass"]


def classify_instances(paths):
    """A templated stem is one program per instance. It passes only if every
    instance passes; otherwise it takes the status of its worst instance."""
    parts = [(path, classify(path.read_text(encoding="latin-1", errors="replace")))
             for path in paths]
    path, worst = min(parts, key=lambda item: WORST_FIRST.index(item[1]["status"]))
    bad = sum(1 for _, part in parts if part["status"] != "pass")
    row = dict(worst)
    for key in ("failed", "tests", "cases"):
        row[key] = sum(part[key] or 0 for _, part in parts)
    if bad:
        row["reason"] = f"{bad} of {len(parts)} instances not passing; {path.stem}: {worst['reason']}"
    else:
        row["reason"] = f"{len(parts)} instances pass; " + worst["reason"]
    return row


def compiler_detail(stem, log_text):
    if not log_text:
        return ""
    lines = log_text.splitlines()
    hits = [i for i, line in enumerate(lines) if stem in line]
    if not hits:
        return ""
    best = ""
    best_dist = 10**9
    for index, line in enumerate(lines):
        if (
            "--- FAIL:" in line
            or line.startswith("gmake")
            or "***" in line
            or not DIAG_RE.search(line)
        ):
            continue
        distance = min(abs(index - hit) for hit in hits)
        if distance <= 60 and distance < best_dist:
            best_dist = distance
            best = line.strip()
    return best


def prepare_library(make, all_stems):
    RESULTS.mkdir(parents=True, exist_ok=True)
    GEN.mkdir(parents=True, exist_ok=True)
    prep = [
        make,
        "-C",
        str(REGRESS),
        "-j1",
        "PORT=lh5801",
        "gen/timeout",
        "gen/lh5801/fwk.lib",
        "gen/lh5801/testfwk.rel",
        "gen/lh5801/support.rel",
        # FWKLIB objects every link depends on. Left unbuilt, each parallel
        # per-test sub-make compiles them at once and corrupts statics.asm.
        "gen/lh5801/statics.rel",
        "gen/lh5801/extern1.rel",
        "gen/lh5801/extern2.rel",
    ]
    if CELL["harness"] == "ucsim":
        # Built here, serially: parallel sub-makes race on its cp/as/rm rule.
        prep.append("gen/lh5801/setjmp.rel")
    subprocess.run(prep, check=True)
    if CELL["harness"] == "ucsim":
        # The C library has about 200 independent objects, so build it in parallel.
        subprocess.run(
            [make, "-C", str(REGRESS), f"-j{os.cpu_count() or 4}", "PORT=lh5801",
             "gen/lh5801/lh5801.lib"],
            check=True, stdout=subprocess.DEVNULL,
        )
    elif "tst__minimal" in all_stems:
        # build-lh5801.sh compiles the vendor runtime library into a cache on
        # the first link. Do that once here instead of in every parallel link.
        subprocess.run(
            [make, "-C", str(REGRESS), "-j1", "PORT=lh5801", "gen/lh5801/tst__minimal.bin"],
            stdout=subprocess.DEVNULL,
        )


def run_make(make, stems, jobs, timeout, log_path, append):
    for stem in stems:
        out = RESULTS / f"{stem}.out"
        if out.exists():
            out.unlink()
        # Templated (TPL) stems concatenate per-instance logs from this
        # directory; stale instance logs would otherwise be reused as-is.
        inst_dir = RESULTS / stem
        if inst_dir.is_dir():
            for inst in inst_dir.glob("*.out"):
                inst.unlink()
    command = [
        make,
        "-C",
        str(REGRESS),
        f"-j{jobs}",
        "-Otarget",
        "PORT=lh5801",
        f"SIM_TIMEOUT={timeout}",
        *emu_args(),
    ]
    command.extend(f"results/lh5801/{stem}.out" for stem in stems)
    log_path.parent.mkdir(parents=True, exist_ok=True)
    mode = "a" if append else "w"
    with log_path.open(mode, encoding="utf-8", errors="replace") as log:
        process = subprocess.Popen(
            command,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            errors="replace",
        )
        assert process.stdout is not None
        for line in process.stdout:
            log.write(line)
            sys.stdout.write(line)
        return process.wait()


CODE_LIMIT = 0xFFF8  # the vectors start here; ROM areas must end below it
MAP_SYM_RE = re.compile(r"^\s+([0-9A-Fa-f]{8})\s+([sl])_(\w+)\s*$", re.M)


def rom_end(base):
    """Highest end address of the ROM areas in a linked program's .map, or
    None when there is no usable map."""
    path = Path(str(base) + ".map")
    if not path.is_file():
        return None
    start, size = {}, {}
    for value, kind, area in MAP_SYM_RE.findall(path.read_text(errors="replace")):
        if area in ROM_AREAS:
            (start if kind == "s" else size)[area] = int(value, 16)
    ends = [start[a] + size.get(a, 0) for a in start if size.get(a, 0)]
    if not ends:
        return None
    end = max(ends)
    # The map gives sizes modulo 64 KB: an area past 0xFFFF wraps to low
    # memory and its map size and end look small. The ROM areas are laid out
    # back to back, so their start plus the bytes the .ihx loads (less the
    # reset vector at 0xFFFE) is the true end.
    ihx = Path(str(base) + ".ihx")
    if ihx.is_file():
        loaded = sum(int(line[1:3], 16)
                     for line in ihx.read_text(errors="replace").splitlines()
                     if line.startswith(":") and line[7:9] == "00" and line[3:7] != "FFFE")
        end = max(end, min(start[a] for a in start if size.get(a, 0)) + loaded)
    return end


def note_image_size(row, stem):
    """A program whose code runs past the vectors wraps around and crashes
    far from the cause. Say so in the reason, so it is not mistaken for a
    code-generation bug."""
    if row["status"] != "invalid":
        return
    inst_dir = RESULTS / stem
    instances = sorted(inst_dir.glob("*.out")) if inst_dir.is_dir() else []
    bases = [GEN / stem / out.stem for out in instances] or [GEN / stem]
    ends = [e for e in (rom_end(b) for b in bases) if e]
    if ends and max(ends) > CODE_LIMIT:
        row["reason"] = f"image too large (code ends at 0x{max(ends):X}); " + row["reason"]


def collect_rows(stems, log_text):
    rows = []
    for stem in stems:
        out = RESULTS / f"{stem}.out"
        if not out.is_file():
            row = {
                "stem": stem,
                "status": "missing",
                "failed": None,
                "tests": None,
                "cases": None,
                "detail": "",
                "reason": "no results file",
            }
        else:
            inst_dir = RESULTS / stem
            instances = sorted(inst_dir.glob("*.out")) if inst_dir.is_dir() else []
            if instances:
                row = classify_instances(instances)
            else:
                row = classify(out.read_text(encoding="latin-1", errors="replace"))
            row["stem"] = stem
            note_image_size(row, stem)
            if row["status"] == "compile":
                extra = compiler_detail(stem, log_text)
                if extra:
                    row["reason"] = extra
        rows.append(row)
    return rows


def ihx_bytes(path):
    total = 0
    for line in path.read_text(errors="replace").splitlines():
        if line.startswith(":") and line[7:9] == "00":
            total += int(line[1:3], 16)
    return total


def rel_areas(path):
    """ROM and RAM bytes of one object module, from its area sizes, and the
    RAM bytes outside overlay (OVR) areas: an overlay area is linked once,
    shared by every module, so only those bytes grow with the module count."""
    if not path.is_file():
        return "", "", ""
    lines = path.read_text(errors="replace").splitlines()
    if not lines or not lines[0].startswith("X"):
        return "", "", ""
    rom = ram = own = 0
    for line in lines:
        parts = line.split()
        if len(parts) >= 4 and parts[0] == "A" and parts[2] == "size":
            size = int(parts[3], 16)
            if parts[1] in ROM_AREAS:
                rom += size
            else:
                ram += size
                flags = int(parts[5], 16) if len(parts) >= 6 and parts[4] == "flags" else 0
                if not flags & 0x04:
                    own += size
    return rom, ram, own


def collect_sizes(stems):
    """One row per linked binary of the given stems: the bytes loaded into
    the simulator (test, framework and the runtime library modules linked
    in), and the ROM/RAM bytes of the test's own object module."""
    ext = BINEXT[CELL["harness"]]
    rows = []
    for stem in stems:
        names = [(stem, GEN / stem)]
        inst_dir = RESULTS / stem
        if inst_dir.is_dir():
            names = [(f"{stem}/{out.stem}", GEN / stem / out.stem)
                     for out in sorted(inst_dir.glob("*.out"))]
        for key, base in names:
            binary = Path(str(base) + ext)
            if not binary.is_file():
                continue
            image = ihx_bytes(binary) if ext == ".ihx" else binary.stat().st_size
            rom, ram, own = rel_areas(Path(str(base) + ".rel"))
            rows.append((key, image, rom, ram, own))
    return rows


def write_sizes(path, rows):
    lines = ["binary,image_bytes,module_rom_bytes,module_ram_bytes,module_ram_own_bytes"]
    lines.extend(f"{key},{image},{rom},{ram},{own}" for key, image, rom, ram, own in rows)
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def error_rows(rows):
    return [row for row in rows if row["status"] != "pass"]


def reason_key(reason):
    text = reason.strip()
    if "unimplemented iCode" in text:
        return "unimplemented iCode"
    match = re.search(r"Undefined Global\s+(\S+)", text)
    if match:
        return f"undefined {match.group(1)}"
    if "simulation killed" in text or text.endswith("timeout"):
        return "simulation timeout"
    if "Invalid instruction" in text or "unknown instruction" in text:
        return "invalid instruction"
    text = re.sub(r"\s+", " ", text)
    text = re.sub(r"0x[0-9a-fA-F]+", "0x…", text)
    return text[:160]


def write_report(path, rows, meta):
    counts = {}
    for row in rows:
        counts[row["status"]] = counts.get(row["status"], 0) + 1
    order = ["pass", "fail", "compile", "timeout", "invalid", "nostop", "missing", "other"]
    lines = [
        "# LH5801 ucsim regression",
        "",
        f"- When: {meta['when']}",
        f"- Compiler: {meta['compiler']} `{meta['sdcc_binary']}` (sha1 {meta['sdcc_sha1'][:12]}, {meta['compiler_rev']})",
        f"- Test database: {meta['testdb']} `{meta['testdb_dir']}` ({meta['testdb_rev']})",
        f"- Test framework: `{meta['framework']}`",
        f"- Simulator: {meta['harness']} `{meta['simulator']}`",
        f"- Work directory: `{meta['workdir']}`",
        f"- Cases: {len(rows)}",
        f"- Timeout: {meta['timeout']}s",
        f"- Jobs: {meta['jobs']}",
        f"- Make exit: {meta['make_exit']}",
        f"- Error limit: {meta['max_errors']}",
        f"- Not run: {meta['not_run']}",
        f"- Excluded by EXCLUDE_lh5801: {meta['excluded']}",
        f"- EXCLUDE_lh5801 of the compiler tree, not applied: {meta['excludes_ignored']}",
        f"- Aborted: {'yes' if meta.get('aborted') else 'no'}",
        "",
        "## Counts",
        "",
        "| Status | Count |",
        "|---|---:|",
    ]
    for status in order:
        if counts.get(status):
            lines.append(f"| {status} | {counts[status]} |")
    lines.append("")
    reasons = {}
    for row in rows:
        if row["status"] == "pass":
            continue
        key = reason_key(row["reason"] or row["detail"] or row["status"])
        reasons[key] = reasons.get(key, 0) + 1
    if reasons:
        lines.append("## Error kinds")
        lines.append("")
        lines.append("| Count | Kind |")
        lines.append("|---:|---|")
        for key, count in sorted(reasons.items(), key=lambda item: (-item[1], item[0]))[:20]:
            lines.append(f"| {count} | {key.replace('|', '/')} |")
        lines.append("")
    for status in order:
        group = [row for row in rows if row["status"] == status]
        if not group:
            continue
        lines.append(f"## {status}")
        lines.append("")
        lines.append("| Case | Result |")
        lines.append("|---|---|")
        for row in group:
            result = (row["reason"] or row["detail"]).replace(" | ", "<br>")
            lines.append(f"| `{row['stem']}` | {result} |")
        lines.append("")
    path.write_text("\n".join(lines), encoding="utf-8")


def write_csv(path, rows):
    lines = ["stem,status,failed,tests,cases,reason"]
    for row in rows:
        reason = (row["reason"] or "").replace('"', "'")
        failed = "" if row["failed"] is None else str(row["failed"])
        tests = "" if row["tests"] is None else str(row["tests"])
        cases = "" if row["cases"] is None else str(row["cases"])
        lines.append(
            f"{row['stem']},{row['status']},{failed},{tests},{cases},\"{reason}\""
        )
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cases", nargs="*", help="case, stem, or source name")
    parser.add_argument("--all", action="store_true", help="run every stem in cases/MakeList")
    parser.add_argument("--smoke", action="store_true", help="run the short bring-up set")
    parser.add_argument("--prefix", default="", help="keep stems that start with this text")
    parser.add_argument("--limit", type=int, default=None, help="run at most this many cases")
    parser.add_argument("--offset", type=int, default=0, help="skip this many cases after filtering")
    parser.add_argument("--timeout", type=int, default=120, help="simulator wall-clock timeout in seconds")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 4, help="parallel make jobs")
    parser.add_argument(
        "--max-errors",
        type=int,
        default=100,
        help="stop after this many results that are not passes; 0 disables the limit",
    )
    parser.add_argument("--batch", type=int, default=24, help="cases per make invocation")
    parser.add_argument("--list", action="store_true", help="print the selected stems and exit")
    parser.add_argument("--compiler", choices=sorted(TREES), default="ours",
                        help="whose sdcc, tools, runtime library and port harness to use")
    parser.add_argument("--testdb", choices=sorted(TREES), default="ours",
                        help="whose support/regression cases to run")
    parser.add_argument("--workdir", help="build and results directory for this pair")
    parser.add_argument("--sdccflags", default="",
                        help="extra compiler options for tests, framework and library (e.g. --frameless)")
    parser.add_argument("--report-dir", help="where to write lh5801.md, lh5801.csv, sizes.csv, run.json")
    parser.add_argument("--ucsim", help=f"ucsim_lh5801 binary (default: {UCSIM_DEFAULT})")
    parser.add_argument("--pc1500sim", help="vendor simulator binary (default: $PC1500SIM, else build/regression-work/pc1500sim/build/pc1500sim, built there when missing)")
    parser.add_argument("--ignore-port-excludes", action="store_true",
                        help="also run the stems the test database lists in EXCLUDE_lh5801")
    parser.add_argument("--clean", action="store_true",
                        help="delete this work directory's gen/ and results/ first")
    parser.add_argument("--check", action="store_true",
                        help="set up the work directory, print what would run, and exit")
    args = parser.parse_args()
    if not args.cases and not args.smoke and not args.prefix and args.limit is None:
        args.all = True

    configure(args)
    make = gmake()
    setup_workdir(make)
    if not MAKE_LIST.is_file():
        subprocess.run(
            [make, "-C", str(REGRESS / "cases")],
            check=True,
        )
    if not MAKE_LIST.is_file():
        sys.exit(f"missing {MAKE_LIST}")

    all_stems = load_make_vars(MAKE_LIST).get("TEST_STEMS", [])
    if not all_stems:
        sys.exit(f"no TEST_STEMS in {MAKE_LIST}")
    db_stems = len(set(all_stems))
    # A case named on the command line still runs even when it is excluded.
    db_excludes = port_excludes(make)
    excluded = set() if args.ignore_port_excludes else db_excludes
    all_stems = [stem for stem in all_stems if stem not in excluded]
    stems = select_stems(args, all_stems)
    if not stems:
        sys.exit("no cases selected")
    if args.list:
        print("\n".join(stems))
        return 0
    info = provenance(make)
    info["stems_in_testdb"] = db_stems
    info["stems_selected"] = len(stems)
    if args.check:
        for key, value in info.items():
            print(f"{key:16} {value}")
        return 0

    if args.clean:
        for directory in (REGRESS / "gen", REGRESS / "results"):
            if directory.is_dir():
                shutil.rmtree(directory)
    REPORT_DIR.mkdir(parents=True, exist_ok=True)
    log_path = REPORT_DIR / "make.log"
    started = time.time()

    def checkpoint(state, rows, sizes, extra=None):
        counts = {}
        for row in rows:
            counts[row["status"]] = counts.get(row["status"], 0) + 1
        data = dict(info, state=state, ran=len(rows), counts=counts,
                    started=datetime.fromtimestamp(started).strftime("%Y-%m-%d %H:%M:%S"),
                    elapsed_s=int(time.time() - started),
                    timeout=args.timeout, jobs=args.jobs, clean=args.clean,
                    excludes_applied=sorted(excluded),
                    tree_excludes=sorted(db_excludes))
        data.update(extra or {})
        write_csv(REPORT_DIR / "lh5801.csv", rows)
        write_sizes(REPORT_DIR / "sizes.csv", sizes)
        (REPORT_DIR / "run.json").write_text(json.dumps(data, indent=1) + "\n")

    checkpoint("running", [], [])
    limit = args.max_errors
    batch_size = max(1, args.batch)
    print(
        f"running {len(stems)} cases ({CELL['compiler']} compiler, {CELL['testdb']} cases) "
        f"on {CELL['harness']}, "
        f"timeout {args.timeout}s, jobs {args.jobs}, "
        f"stop after {limit or 'all'} errors"
    )
    prepare_library(make, all_stems)
    rows = []
    sizes = []
    make_exit = 0
    ran = 0
    aborted = False
    for start in range(0, len(stems), batch_size):
        batch = stems[start : start + batch_size]
        make_exit = run_make(
            make, batch, args.jobs, args.timeout, log_path, append=start > 0
        )
        log_text = log_path.read_text(encoding="utf-8", errors="replace")
        rows.extend(collect_rows(batch, log_text))
        sizes.extend(collect_sizes(batch))
        checkpoint("running", rows, sizes)
        ran += len(batch)
        errors = len(error_rows(rows))
        passes = ran - errors
        print(f"progress {ran}/{len(stems)}: {passes} pass, {errors} errors", flush=True)
        if limit and errors >= limit:
            aborted = True
            print(
                f"abort: {errors} errors reached the limit of {limit}; "
                f"{len(stems) - ran} cases not run",
                flush=True,
            )
            break

    meta = {
        "when": datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M UTC"),
        "timeout": args.timeout,
        "jobs": args.jobs,
        "make_exit": make_exit,
        "max_errors": "none" if not limit else limit,
        "not_run": len(stems) - ran,
        "excluded": ", ".join(sorted(excluded)) or "none",
        "excludes_ignored": ", ".join(sorted(db_excludes - excluded)) or "none",
        "aborted": aborted,
    }
    meta.update(info)
    report = REPORT_DIR / "lh5801.md"
    csv_path = REPORT_DIR / "lh5801.csv"
    write_report(report, rows, meta)
    checkpoint("aborted" if aborted else "done", rows, sizes,
               {"make_exit": make_exit, "not_run": len(stems) - ran})

    counts = {}
    for row in rows:
        counts[row["status"]] = counts.get(row["status"], 0) + 1
    summary = ", ".join(f"{counts[key]} {key}" for key in sorted(counts))
    print(f"{summary}")
    print(f"report {report}")
    print(f"csv {csv_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
