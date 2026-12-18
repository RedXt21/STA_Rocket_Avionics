import serial, tkinter as tk, tkintermapview

ser = serial.Serial("COM5", 115200, timeout=0.1)
root = tk.Tk(); root.title("STA GPS"); root.geometry("900x650")
m = tkintermapview.TkinterMapView(root); m.pack(fill="both", expand=True)
m.set_zoom(17); marker = None; path = []

def to_deg(v, h):                       # NMEA ddmm.mmmm -> degrees
    d = int(float(v) / 100); deg = d + (float(v) - d * 100) / 60
    return -deg if h in "SW" else deg

def update():
    global marker
    while ser.in_waiting:
        p = ser.readline().decode(errors="ignore").strip().split(",")
        if p[0].endswith("GGA") and len(p) > 9 and p[6] not in ("", "0"):
            lat, lon = to_deg(p[2], p[3]), to_deg(p[4], p[5])
            path.append((lat, lon))
            if marker: marker.set_position(lat, lon)
            else: marker = m.set_marker(lat, lon, text="Rocket"); m.set_position(lat, lon)
            marker.set_text(f"alt {p[9]} m, sats {p[7]}")
            if len(path) > 1: m.set_path(path)
    root.after(200, update)

update(); root.mainloop()