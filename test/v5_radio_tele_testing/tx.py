import serial, time
s = serial.Serial("COM4", 57600, timeout=1)
n = 0
while True:
    msg = f"Text to Abraham\n ,{n},{time.time():.2f}\n"
    s.write(msg.encode())
    print("sent:", msg.strip())
    n += 1
    time.sleep(1)