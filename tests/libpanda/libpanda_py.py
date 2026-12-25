import ctypes
import os

from panda import DLC_TO_LEN, LEN_TO_DLC

libpanda_dir = os.path.dirname(os.path.abspath(__file__))
libpanda_fn = os.path.join(libpanda_dir, "libpanda.so")


libpanda = ctypes.CDLL(libpanda_fn)


class CANPacket(ctypes.Structure):
  # opaque, the layout is up to opendbc
  _fields_ = [("_storage", ctypes.c_uint32 * ((ctypes.c_uint32.in_dll(libpanda, "can_packet_size").value + 3) // 4))]

  @property
  def addr(self) -> int:
    return libpanda.can_packet_addr(self)

  @property
  def bus(self) -> int:
    return libpanda.can_packet_bus(self)

  @property
  def data_len_code(self) -> int:
    return libpanda.can_packet_data_len_code(self)

  @property
  def data(self) -> bytes:
    return bytes(libpanda.can_packet_data(self, i) for i in range(DLC_TO_LEN[self.data_len_code]))


class CANRing(ctypes.Structure):
  _fields_ = [
    ("w_ptr", ctypes.c_uint32),
    ("r_ptr", ctypes.c_uint32),
    ("fifo_size", ctypes.c_uint32),
    ("elems", ctypes.POINTER(CANPacket)),
  ]


for name in ("rx_q", "tx1_q", "tx2_q", "tx3_q"):
  setattr(libpanda, name, ctypes.POINTER(CANRing).in_dll(libpanda, name))

for name, argtypes, restype in (
  ("can_packet_addr", [ctypes.POINTER(CANPacket)], ctypes.c_uint32),
  ("can_packet_bus", [ctypes.POINTER(CANPacket)], ctypes.c_uint8),
  ("can_packet_data_len_code", [ctypes.POINTER(CANPacket)], ctypes.c_uint8),
  ("can_packet_data", [ctypes.POINTER(CANPacket), ctypes.c_uint8], ctypes.c_uint8),
  ("can_packet_set", [ctypes.POINTER(CANPacket), ctypes.c_uint32, ctypes.c_bool, ctypes.c_uint8, ctypes.c_uint8, ctypes.c_char_p], None),
  ("set_safety_hooks", [ctypes.c_uint16, ctypes.c_uint16], ctypes.c_int),
  ("can_pop", [ctypes.POINTER(CANRing), ctypes.POINTER(CANPacket)], ctypes.c_bool),
  ("can_push", [ctypes.POINTER(CANRing), ctypes.POINTER(CANPacket)], ctypes.c_bool),
  ("comms_can_read", [ctypes.POINTER(ctypes.c_uint8), ctypes.c_uint32], ctypes.c_uint32),
  ("comms_can_write", [ctypes.c_char_p, ctypes.c_uint32], None),
  ("comms_can_reset", [], None),
  ("can_slots_empty", [ctypes.POINTER(CANRing)], ctypes.c_uint32),
  ("get_safety_tx_blocked", [], ctypes.c_uint32),
  ("get_tx_checksum_error_cnt", [ctypes.c_uint8], ctypes.c_uint32),
):
  func = getattr(libpanda, name)
  func.argtypes = argtypes
  func.restype = restype


def make_CANPacket(addr: int, bus: int, dat) -> CANPacket:
  ret = CANPacket()
  libpanda.can_packet_set(ret, addr, addr >= 0x800, bus, LEN_TO_DLC[len(dat)], bytes(dat))
  return ret
