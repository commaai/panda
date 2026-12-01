#!/usr/bin/env python3
import unittest

from opendbc.car.structs import CarParams
from panda import DLC_TO_LEN, pack_can_buffer
from panda.tests.libpanda import libpanda_py

lpp = libpanda_py.libpanda


def frame(addr=0x130, bus=1, dat=bytes(range(64))):
  pkt = libpanda_py.make_CANPacket(addr, bus, dat)
  pkt.fd = 1 if len(dat) > 8 else 0
  lpp.can_set_checksum(pkt)
  return pkt


def drain(q):
  pkts = []
  pkt = libpanda_py.CANPacket()
  while lpp.can_pop(q, pkt):
    pkts.append((pkt.addr, bytes(pkt.data[:DLC_TO_LEN[pkt.data_len_code]]), pkt.bus, pkt.rejected, pkt.returned))
    pkt = libpanda_py.CANPacket()
  return pkts


class TestCanReply(unittest.TestCase):
  # the safety layer's reply goes out from the receive path at once, or not at all

  def setUp(self):
    lpp.set_safety_hooks(CarParams.SafetyModel.allOutput, 0)
    for q in (lpp.rx_q, lpp.tx1_q, lpp.tx2_q, lpp.tx3_q):
      drain(q)
    lpp.comms_can_reset()

  def queues(self):
    return [drain(q) for q in (lpp.tx1_q, lpp.tx2_q, lpp.tx3_q)]

  def test_reply_sent_from_receive_path(self):
    lpp.set_test_reply_hook(True)
    msg = frame()
    self.assertEqual(lpp.can_rx_safety(msg), -1)  # allOutput forwards nothing

    out = libpanda_py.CANPacket()
    self.assertTrue(lpp.can_pop(lpp.tx2_q, out))
    self.assertEqual((out.addr, out.bus, out.fd, out.extended, out.data_len_code), (0x130, 1, 1, 0, msg.data_len_code))
    self.assertEqual((out.rejected, out.returned), (0, 0))
    self.assertEqual(bytes(out.data[:64]), bytes([0xFF]) + bytes(range(1, 64)))
    self.assertTrue(lpp.can_check_checksum(out))  # the driver sends only frames with a valid checksum
    self.assertEqual(self.queues(), [[], [], []])  # sent once

  def test_reply_goes_out_on_the_received_bus(self):
    lpp.set_test_reply_hook(True)
    for bus in range(3):
      lpp.can_rx_safety(frame(bus=bus))
      self.assertEqual([len(q) for q in self.queues()], [int(b == bus) for b in range(3)])

  def test_reply_dropped_when_queue_not_empty(self):
    lpp.set_test_reply_hook(True)
    waiting = frame(addr=0x200, dat=bytes(8))
    self.assertTrue(lpp.can_push(lpp.tx2_q, waiting))
    lpp.can_rx_safety(frame())
    self.assertEqual(self.queues(), [[], [(0x200, bytes(8), 1, 0, 0)], []])  # dropped, not kept for later

    # another bus's queue doesn't matter
    self.assertTrue(lpp.can_push(lpp.tx1_q, waiting))
    lpp.can_rx_safety(frame())
    self.assertEqual([len(q) for q in self.queues()], [1, 1, 0])

  def test_no_reply(self):
    # a mode with no reply hook, and a hook that declines
    lpp.can_rx_safety(frame())
    lpp.set_test_reply_hook(False)
    lpp.can_rx_safety(frame())
    self.assertEqual(self.queues(), [[], [], []])


class TestBus3Send(unittest.TestCase):
  # the host's frames for bus 3 run through the safety layer's TX hook, then go nowhere: bus 3 has no CAN hardware

  def setUp(self):
    lpp.comms_can_reset()
    for q in (lpp.rx_q, lpp.tx1_q, lpp.tx2_q, lpp.tx3_q):
      drain(q)

  def send_from_host(self, addr, bus, dat):
    for chunk in pack_can_buffer([(addr, dat, bus)]):
      lpp.comms_can_write(bytes(chunk), len(chunk))

  def test_allowed_bus3_frame_dropped_silently(self):
    lpp.set_safety_hooks(CarParams.SafetyModel.allOutput, 0)
    blocked, tx_overflow, rx_overflow = lpp.safety_tx_blocked.value, lpp.tx_buffer_overflow.value, lpp.rx_buffer_overflow.value
    self.send_from_host(0x540, 3, bytes(8))
    self.assertEqual([drain(q) for q in (lpp.tx1_q, lpp.tx2_q, lpp.tx3_q)], [[], [], []])  # not sent
    self.assertEqual(drain(lpp.rx_q), [])  # not echoed, as rejected or as sent
    self.assertEqual((lpp.safety_tx_blocked.value, lpp.tx_buffer_overflow.value, lpp.rx_buffer_overflow.value),
                     (blocked, tx_overflow, rx_overflow))

  def test_bus3_frame_runs_tx_hook_first(self):
    # a mode whose TX hook blocks everything rejects the bus 3 frame, so the hook ran before the bus check
    lpp.set_safety_hooks(CarParams.SafetyModel.noOutput, 0)
    blocked = lpp.safety_tx_blocked.value
    self.send_from_host(0x540, 3, bytes(8))
    self.assertEqual(drain(lpp.rx_q), [(0x540, bytes(8), 3, 1, 0)])
    self.assertEqual(lpp.safety_tx_blocked.value, blocked + 1)


if __name__ == "__main__":
  unittest.main()
