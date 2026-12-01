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
  def setUp(self):
    lpp.set_safety_hooks(CarParams.SafetyModel.allOutput, 0)
    lpp.timer.value = 0
    # clear what an earlier test left: a pending reply, the queues
    lpp.can_init_all()
    for q in (lpp.rx_q, lpp.tx1_q, lpp.tx2_q, lpp.tx3_q):
      drain(q)
    lpp.comms_can_reset()

  def receive(self, msg, rx_ts):
    lpp.timer.value = rx_ts
    return lpp.can_rx_safety(msg, rx_ts)

  def pop_reply(self, bus, ts):
    lpp.timer.value = ts
    out = libpanda_py.CANPacket()
    return lpp.can_reply_pop(bus, out), out

  def test_reply_handed_on(self):
    lpp.set_test_reply_hook(3300)
    msg = frame()
    self.assertEqual(self.receive(msg, 1000), -1)  # allOutput forwards nothing

    ok, out = self.pop_reply(1, 1100)
    self.assertTrue(ok)
    self.assertEqual((out.addr, out.bus, out.fd, out.extended, out.data_len_code), (0x130, 1, 1, 0, msg.data_len_code))
    self.assertEqual((out.rejected, out.returned), (0, 0))
    self.assertEqual(bytes(out.data[:64]), bytes([0xFF]) + bytes(range(1, 64)))
    self.assertTrue(lpp.can_check_checksum(out))  # the driver sends only frames with a valid checksum

    # handed on once
    self.assertFalse(self.pop_reply(1, 1101)[0])

  def test_reply_goes_out_on_the_received_bus(self):
    lpp.set_test_reply_hook(1000)
    for bus in range(3):
      self.receive(frame(bus=bus), 0)
      self.assertEqual([self.pop_reply(b, 10)[0] for b in range(3)], [b == bus for b in range(3)])

  def test_reply_past_deadline_dropped(self):
    lpp.set_test_reply_hook(2500)
    self.receive(frame(), 5000)
    self.assertFalse(self.pop_reply(1, 5000 + 2501)[0])
    self.assertFalse(self.pop_reply(1, 5000 + 2502)[0])  # dropped, not kept for later

  def test_reply_at_deadline_sent(self):
    lpp.set_test_reply_hook(2500)
    self.receive(frame(), 5000)
    self.assertTrue(self.pop_reply(1, 5000 + 2500)[0])

  def test_deadline_across_timer_wrap(self):
    lpp.set_test_reply_hook(2500)
    self.receive(frame(), 2**32 - 50)
    self.assertTrue(self.pop_reply(1, 50)[0])
    self.receive(frame(), 2**32 - 50)
    self.assertFalse(self.pop_reply(1, 2451)[0])  # 2501 us after the receive

  def test_no_reply(self):
    # a mode with no reply hook, and a hook that declines
    self.receive(frame(), 0)
    lpp.set_test_reply_hook(0)
    self.receive(frame(), 0)
    self.assertFalse(any(self.pop_reply(bus, 10)[0] for bus in range(3)))

  def test_pending_reply_cleared_on_can_init(self):
    # a safety mode change ends with can_init_all: a reply decided by the old mode never goes out after it
    lpp.set_test_reply_hook(3300)
    self.receive(frame(addr=0x130), 0)
    lpp.can_init_all()
    self.assertFalse(self.pop_reply(1, 100)[0])

  def test_newer_reply_replaces_pending(self):
    lpp.set_test_reply_hook(3300)
    self.receive(frame(addr=0x130), 0)
    self.receive(frame(addr=0x131), 200)
    ok, out = self.pop_reply(1, 300)
    self.assertTrue(ok)
    self.assertEqual(out.addr, 0x131)
    self.assertFalse(self.pop_reply(1, 301)[0])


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
