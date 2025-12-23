import socket
import struct
import time

# Configuration
IP_ADDR = '192.168.1.30'
PORT = 502

def send_request(sock, transaction_id, func_code, start_addr, quantity_or_val):
    # Transaction ID (2 bytes), Protocol ID (2 bytes), Length (2 bytes), Unit ID (1 byte)
    # Function Code (1 byte), Start Address (2 bytes), Quantity/Value (2 bytes)
    
    # Header: TID, PID=0, Len=6, UID=1
    header = struct.pack('>HHHB', transaction_id, 0, 6, 1)
    # PDU: Func, Addr, Quant/Val
    pdu = struct.pack('>BHH', func_code, start_addr, quantity_or_val)
    
    req = header + pdu
    sock.send(req)
    
    # Receive Header (7 bytes)
    resp_header = sock.recv(7)
    if len(resp_header) < 7:
        print(f"Error: Incomplete header received {resp_header}")
        return None
        
    tid, pid, length, uid = struct.unpack('>HHHB', resp_header)
    
    # Receive PDU (Length - 1 byte for UID which was already read? No, Length includes UID)
    # Length in header is number of bytes following. UID is 1 byte. So we need to read Length-1 more bytes.
    pdu_len = length - 1
    resp_pdu = sock.recv(pdu_len)
    
    return resp_pdu

def parse_float(bytes_data):
    # Modbus implies Big Endian float usually (ABCD)
    return struct.unpack('>f', bytes_data)[0]

def main():
    print(f"Connecting to {IP_ADDR}:{PORT}...")
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(3.0)
        s.connect((IP_ADDR, PORT))
        print("Connected!\n")
        
        # Test 1: Read Input Registers (0-11)
        # 0x04: Read Input Registers. Addr 0, Qty 12
        print("Test 1: Reading Sensor Data (FC 04, 0-11)...")
        resp = send_request(s, 1, 4, 0, 12)
        if resp:
            func = resp[0]
            if func == 0x84:
                print(f"Error: Exception Code {resp[1]}")
            else:
                byte_count = resp[1]
                data = resp[2:]
                # Voltage: Bytes 0-3
                volts = parse_float(data[0:4])
                amps = parse_float(data[4:8])
                watts = parse_float(data[8:12])
                kwh = parse_float(data[12:16])
                print(f"  [Voltage] {volts:.2f} V")
                print(f"  [Current] {amps:.3f} A")
                print(f"  [Power  ] {watts:.2f} W")
                print(f"  [Energy ] {kwh:.3f} Wh")
        else:
            print("No response")
        print("-" * 30)

        # Test 2: Read Control Params (FC 03)
        # 0x03: Read Holding Regs. Addr 100, Qty 5
        print("Test 2: Reading Control Params (FC 03, 100-104)...")
        resp = send_request(s, 2, 3, 100, 5)
        if resp:
             if resp[0] == 0x83:
                 print(f"Error: Exception Code {resp[1]}")
             else:
                 # Relay State at 100 (2 bytes)
                 relay_state = struct.unpack('>H', resp[2:4])[0]
                 print(f"  [Relay State] {'ON' if relay_state else 'OFF'}")
        
        print("-" * 30)
        
        # Test 3: Relay Control Test (Automated)
        print("Test 3: Relay Control Test")
        print("  -> Sending RELAY ON...")
        send_request(s, 3, 6, 100, 1)
        time.sleep(1.0)
        
        print("  -> Sending RELAY OFF...")
        send_request(s, 4, 6, 100, 0)
        
        s.close()
        print("\nTest Complete.")
        
    except socket.error as e:
        print(f"Socket Error: {e}")
    except Exception as e:
        print(f"Error: {e}")

if __name__ == "__main__":
    main()
