#!/usr/bin/env python3
import glob
import os
import re
import subprocess
import tempfile
import unittest

HERE = os.path.abspath(os.path.dirname(__file__))
ROOT = os.path.realpath(os.path.join(HERE, "../../"))

ASM_FLAGS = ["-mcpu=cortex-m7", "-mthumb", "-mfpu=fpv5-d16", "-mhard-float"]


def assembly_functions():
  # name -> its instructions, from the assembler's listing since that has the macros expanded
  funcs = {}
  for fn in glob.glob(f"{ROOT}/board/**/*.s", recursive=True):
    with tempfile.TemporaryDirectory() as d:
      subprocess.check_call(["arm-none-eabi-gcc", *ASM_FLAGS, "-c", fn, f"-Wa,-alm={d}/listing", "-o", f"{d}/out.o"])
      with open(f"{d}/listing") as f:
        listing = f.read()
    name = None
    declared = set(re.findall(r"\.type\s+(\w+),\s*%function", listing))
    for line in listing.splitlines():
      m = re.fullmatch(r"\s*\d+ (?:[0-9a-f]{4} [0-9A-F ]+)?\s*((?:>\s*)*)(.*)", line)
      if m is None:
        continue
      code = re.sub(r"/\*.*?\*/|/\*.*|@.*", "", m[2]).strip()
      if (label := re.fullmatch(r"(\w+):", code)) and label[1] in declared:
        name = label[1]
        funcs[name] = []
      elif code.startswith(".size"):
        name = None
      elif name is not None and code:
        funcs[name].append(code)
  return funcs


def leaves(code):
  # the instructions that may go to another function: calls, branches that aren't to a local label, and writes to pc
  ret = []
  saved = {" ".join(c.split(None, 1)) for c in code}
  for c in code:
    op, args = (c.split(None, 1) + [""])[:2]
    branch = re.match(r"cb|b(?!ic|f|kpt)", op) is not None
    local = re.search(r"(^|[\s,])(\.L\w+|\d+[bf])$", args) is not None
    # back to the caller, with lr or what was pushed from it
    returns = (f"{op} {args}" == "bx lr") or (op == "pop" and "pc" in args and f"push {args.replace('pc', 'lr')}" in saved)
    writes_pc = re.match(r"(pc|r15)\b", args) or (re.match(r"pop|ldm", op) and re.search(r"\b(pc|r15)\b", args))
    call = re.fullmatch(r"blx?(\.[nw])?|tb[bh]|svc", op)
    if (call or (branch and not local) or writes_pc) and not returns:
      ret.append(c)
  return ret


class TestExternalLeaf(unittest.TestCase):
  def test_calls_nothing(self):
    # misrable trusts these lists, so what they say has to be true
    names = []
    for fn in ("external_leaf.txt", "external_leaf_panda.txt"):
      with open(os.path.join(HERE, fn)) as f:
        names += [l.strip() for l in f if l.strip() and not l.startswith("#")]
    funcs = assembly_functions()
    for name in names:
      with self.subTest(name):
        assert funcs.get(name), "not in the assembly"
        ops = [c.split()[0] for c in leaves(funcs[name])]
        # jump_to_image leaves for the other image, for good
        assert ops == (["bx"] if name == "jump_to_image" else []), leaves(funcs[name])


if __name__ == "__main__":
  unittest.main()
