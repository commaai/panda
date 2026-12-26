#!/usr/bin/env python3
import ctypes
import random
import unittest

from panda import Panda
from panda.tests.libpanda import libpanda_py

lpp = libpanda_py.libpanda

C_TYPES = {"B": ctypes.c_uint8, "H": ctypes.c_uint16, "I": ctypes.c_uint32}


class TestHealth(unittest.TestCase):
  def _check(self, func, packet_struct, size):
    assert packet_struct.size == size

    # the firmware's struct has the same fields, with the compiler's padding
    types = [C_TYPES[c] for c in packet_struct.format.lstrip("<")]
    fields = [(f"f{i}", t) for i, t in enumerate(types)]
    health_t = type("health_t", (ctypes.Structure,), {"_fields_": fields})

    for _ in range(200):
      vals = tuple(random.getrandbits(8 * ctypes.sizeof(t)) for t in types)
      resp = (ctypes.c_uint8 * 0x40)(*[0xAA] * 0x40)
      assert func(resp, ctypes.byref(health_t(*vals))) == size
      assert packet_struct.unpack(bytes(resp[:size])) == vals
      assert bytes(resp[size:]) == b"\xaa" * (0x40 - size)

  def test_health_packet(self):
    self._check(lpp.health_packet, Panda.HEALTH_STRUCT, 48)

  def test_can_health_packet(self):
    self._check(lpp.can_health_packet, Panda.CAN_HEALTH_STRUCT, 64)


if __name__ == "__main__":
  unittest.main()
