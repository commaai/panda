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
  for fn in glob.glob(f"{ROOT}/board/stm32h7/*.s"):
    with tempfile.TemporaryDirectory() as d:
      subprocess.check_call(["arm-none-eabi-gcc", *ASM_FLAGS, "-c", fn, f"-Wa,-alm={d}/listing", "-o", f"{d}/out.o"])
      with open(f"{d}/listing") as f:
        listing = f.read()
    name = None
    for line in listing.splitlines():
      m = re.fullmatch(r"\s*\d+ (?:[0-9a-f]{4} [0-9A-F ]+)?\s*((?:>\s*)*)(.*)", line)
      if m is None:
        continue
      code = re.sub(r"/\*.*?\*/|/\*.*|@.*", "", m[2]).strip()
      if label := re.fullmatch(r"([A-Za-z_]\w*):", code):
        name = label[1]
        funcs[name] = []
      elif code.startswith(".size"):
        name = None
      elif name is not None and code:
        funcs[name].append(code)
  return funcs


def leaves(code):
  # the instructions that may go to another function: branches that aren't to a local label, and writes to pc
  ret = []
  for c in code:
    op, args = (c.split(None, 1) + [""])[:2]
    branch = re.match(r"cb|b(?!ic|f|kpt)", op) is not None
    local = re.search(r"(^|[\s,])(\.L\w+|\d+[bf])$", args) is not None
    returns = (op == "bx") and (args == "lr")
    if (branch and not local and not returns) or re.match(r"tb[bh]|svc", op) or args.startswith("pc,"):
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
        # jump_to_image leaves for the other image, for good
        assert len(leaves(funcs[name])) == (1 if name == "jump_to_image" else 0), leaves(funcs[name])


if __name__ == "__main__":
  unittest.main()
