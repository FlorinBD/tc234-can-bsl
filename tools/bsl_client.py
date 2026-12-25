import struct
import time
import can

ID_CMD_RX   = 0x100  # PC -> TC234 (Comenzi)
ID_RESP_TX  = 0x101  # TC234 -> PC (Raspunsuri)
ID_BURST_RX = 0x102  # PC -> TC234 (Date rapide in DSPR)

CMD_READ32             = 0x01
CMD_SET_ADDR           = 0x02
CMD_WRITE32            = 0x03
CMD_FLASH_ERASE        = 0x04
CMD_FLASH_PAGE_START   = 0x05
CMD_FLASH_PAGE_WRITE   = 0x06
CMD_SYSTEM_RESET       = 0x07
CMD_GET_ADDR           = 0x08
CMD_FLASH_DISABLE_PROT = 0x09
CMD_DFLASH_PAGE_START  = 0x0A
CMD_DFLASH_PAGE_WRITE  = 0x0B


class TC234BSLClient:
    def __init__(self, interface="socketcan", channel="can0", bitrate=500000):
        self.bus = can.Bus(interface=interface, channel=channel, bitrate=bitrate)

    def send_cmd(self, cmd: int, arg1: int = 0, arg2: int = 0, high: int = 0, timeout: float = 2.0):
        low = (cmd & 0xFF) | ((arg1 & 0xFF) << 8) | ((arg2 & 0xFFFF) << 16)
        payload = struct.pack("<II", low, high)
        msg = can.Message(arbitration_id=ID_CMD_RX, data=payload, is_extended_id=False)
        self.bus.send(msg)

        deadline = time.time() + timeout
        while time.time() < deadline:
            rx = self.bus.recv(timeout=0.1)
            if rx and rx.arbitration_id == ID_RESP_TX and len(rx.data) == 8:
                status, data = struct.unpack("<II", rx.data)
                if (status & 0xFF00) == 0xEE00:
                    raise RuntimeError(f"BSL Error status=0x{status:08X}, FSR=0x{data:08X}")
                return status, data
        raise TimeoutError(f"Timeout asteptand raspuns la CMD 0x{cmd:02X}")

    def read32(self, addr: int) -> int:
        _, val = self.send_cmd(CMD_READ32, high=addr)
        return val

    def write32(self, addr: int, val: int, cpu_endinit: bool = False, safety_endinit: bool = False) -> int:
        flags = (1 if cpu_endinit else 0) | (2 if safety_endinit else 0)
        self.send_cmd(CMD_SET_ADDR, high=addr)
        _, readback = self.send_cmd(CMD_WRITE32, arg1=flags, high=val)
        return readback

    def burst_write_dspr(self, dspr_addr: int, data: bytes):
        if len(data) % 8 != 0:
            data += b"\xFF" * (8 - (len(data) % 8))

        self.send_cmd(CMD_SET_ADDR, high=dspr_addr)

        for offset in range(0, len(data), 8):
            chunk = data[offset:offset + 8]
            msg = can.Message(arbitration_id=ID_BURST_RX, data=chunk, is_extended_id=False)
            self.bus.send(msg)
            time.sleep(0.00005)

        _, final_ptr = self.send_cmd(CMD_GET_ADDR)
        expected_ptr = dspr_addr + len(data)
        if final_ptr != expected_ptr:
            raise RuntimeError(f"Burst mismatch: expected 0x{expected_ptr:08X}, got 0x{final_ptr:08X}")

    def disable_flash_protection(self, ucb_id: int = 0, password_words=None):
        """
        ucb_id: 0 = UCB_PFLASH, 1 = UCB_DFLASH, 2 = UCB_DBG
        password_words: lista de 8 int-uri uint32 (default: 8 x 0x00000000)
        """
        if password_words is None:
            password_words = [0] * 8
        if len(password_words) != 8:
            raise ValueError("Parola UCB trebuie sa contina exact 8 cuvinte de 32-bit (32 bytes).")

        pw_bytes = struct.pack("<8I", *password_words)
        self.burst_write_dspr(0x70000000, pw_bytes)
        self.send_cmd(CMD_FLASH_DISABLE_PROT, arg1=ucb_id, arg2=0x0000)
        print(f"Protectie UCB (ID={ucb_id}) dezactivata cu succes!")

    def flash_erase(self, start_addr: int, sector_count: int):
        print(f"Stergere {sector_count} sectoare Flash de la 0x{start_addr:08X}...")
        self.send_cmd(CMD_FLASH_ERASE, arg1=sector_count, high=start_addr, timeout=5.0)

    def flash_program_bin(self, pflash_addr: int, bin_data: bytes):
        if len(bin_data) % 256 != 0:
            bin_data += b"\xFF" * (256 - (len(bin_data) % 256))

        dspr_buffer = 0x70000000
        total_pages = len(bin_data) // 256

        for page_idx in range(total_pages):
            page_offset = page_idx * 256
            page_bytes = bin_data[page_offset:page_offset + 256]
            target_flash_addr = pflash_addr + page_offset

            self.burst_write_dspr(dspr_buffer, page_bytes)
            self.send_cmd(CMD_FLASH_PAGE_START, high=target_flash_addr)
            self.send_cmd(CMD_FLASH_PAGE_WRITE, arg2=0x0000)

            if (page_idx + 1) % 16 == 0 or (page_idx + 1) == total_pages:
                print(f"Programat {page_idx + 1}/{total_pages} pagini PFlash (0x{target_flash_addr:08X})")

    def dflash_read_bytes(self, dflash_addr: int, length: int) -> bytes:
        """Citeste bloc de date din DFlash0 (ex. 0xAF000000) in multiplu de 4 bytes."""
        if length % 4 != 0:
            raise ValueError("Lungimea de citire trebuie sa fie multiplu de 4 bytes.")
        out = bytearray()
        for offset in range(0, length, 4):
            val = self.read32(dflash_addr + offset)
            out.extend(struct.pack("<I", val))
        return bytes(out)

    def dflash_program_bytes(self, dflash_addr: int, data: bytes):
        """Scrie date in DFlash0 in pagini de 32 bytes (necesita sector sters in prealabil)."""
        if len(data) % 32 != 0:
            data += b"\x00" * (32 - (len(data) % 32))

        dspr_buffer = 0x70000000
        total_pages = len(data) // 32

        for page_idx in range(total_pages):
            page_offset = page_idx * 32
            page_bytes = data[page_offset:page_offset + 32]
            target_addr = dflash_addr + page_offset

            self.burst_write_dspr(dspr_buffer, page_bytes)
            self.send_cmd(CMD_DFLASH_PAGE_START, high=target_addr)
            self.send_cmd(CMD_DFLASH_PAGE_WRITE, arg2=0x0000)

            if (page_idx + 1) % 32 == 0 or (page_idx + 1) == total_pages:
                print(f"Programat {page_idx + 1}/{total_pages} pagini DFlash (0x{target_addr:08X})")

    def reset_target(self):
        self.send_cmd(CMD_SYSTEM_RESET, high=0x52535421)
        print("Reset sistem executat!")


if __name__ == "__main__":
    client = TC234BSLClient(interface="socketcan", channel="can0", bitrate=500000)
    chip_id = client.read32(0xF0036140)
    print(f"TC234 SCU_CHIPID: 0x{chip_id:08X}")
