import unittest
from boot_restore import FLASH, BOOT, SECTOR, plan, reference, write_sector

REF = bytes((i % 251) for i in range(FLASH))

class TestBootRestore(unittest.TestCase):
    def test_match(self):
        self.assertEqual(plan(reference(REF, REF), REF, REF), [])

    def test_header_last(self):
        data = bytearray(REF)
        data[:BOOT] = b"\xff" * BOOT
        self.assertEqual(plan(REF, data, data), [0x1000, 0x2000, 0x3000, 0])

    def test_single_sector(self):
        data = bytearray(REF)
        data[0x2000] ^= 1
        self.assertEqual(plan(REF, data, data), [0x2000])

    def test_nonboot_mismatch(self):
        for addr in (BOOT, FLASH - 1):
            data = bytearray(REF)
            data[addr] ^= 1
            with self.assertRaises(ValueError):
                plan(REF, data, data)

    def test_two_reads_and_size(self):
        data = bytearray(REF)
        data[0] ^= 1
        with self.assertRaises(ValueError):
            plan(REF, REF, data)
        with self.assertRaises(ValueError):
            reference(REF, data)
        with self.assertRaises(ValueError):
            plan(REF, REF[:-1], REF[:-1])

    def test_invalid_boot_reference(self):
        with self.assertRaises(ValueError):
            reference(bytes(FLASH), bytes(FLASH))

    def test_transport_range_guard(self):
        for addr in (-SECTOR, 1, BOOT, FLASH):
            with self.assertRaises(ValueError):
                write_sector(None, addr, b"\0"*SECTOR)
        with self.assertRaises(ValueError):
            write_sector(None, 0, b"\0"*(SECTOR-1))

if __name__ == "__main__":
    unittest.main()
