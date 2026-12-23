#!/usr/bin/env python3
"""Generate compile_commands.json from `make -nB` output (for clangd / IntelliSense)."""
import json, os, re, shlex, subprocess

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = subprocess.run(["make", "-nB", "--no-print-directory"], cwd=root,
                     capture_output=True, text=True, check=True).stdout
entries = []
for line in out.splitlines():
    args = shlex.split(line)
    if not args or "-c" not in args:
        continue
    src = next((a for a in args if re.search(r"\.(c|cc|cpp|cxx)$", a)), None)
    if src:
        entries.append({"directory": root, "arguments": args, "file": src})
with open(os.path.join(root, "compile_commands.json"), "w") as f:
    json.dump(entries, f, indent=2)
print(f"wrote {len(entries)} entries to compile_commands.json")
