#!/usr/bin/env python3
"""Registra por USB las filas CSV que imprime el firmware (1 Hz), sin depender del WiFi.

Uso:  python tools/serial_log.py [--port COM3] [--out logs/mi_ensayo.csv]
Requiere pyserial (pip install pyserial). Las carpetas logs/ y los *.csv están en .gitignore.
Si el USB se desconecta, reintenta solo y sigue escribiendo en el mismo archivo.
"""
import argparse, datetime, os, re, sys, time
import serial
from serial.tools import list_ports

HEADER = "t_ms,panel_v,panel_ma,panel_mw,panel_st,bat_v,bat_ma,bat_mw,bat_st,load_v,load_ma,load_mw,load_st"
ROW = re.compile(r"^\d+,")  # las filas empiezan por t_ms; el resto (debug de WiFiManager, IP) se ignora


def find_port():
    for p in list_ports.comports():
        if p.vid == 0x1A86:  # CH340 de la D1 mini
            return p.device
    sys.exit("No encuentro la placa (CH340). Indica el puerto con --port COM3")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port")
    ap.add_argument("--out")
    a = ap.parse_args()
    port = a.port or find_port()
    stamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    out = a.out or os.path.join("logs", f"solar_{stamp}.csv")
    os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
    n = 0
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write(f"# shunt_ohm=0.1,start={datetime.datetime.now().isoformat(timespec='seconds')}\n{HEADER}\n")
        print(f"Registrando {port} -> {out} (Ctrl+C para parar)")
        while True:
            try:
                with serial.Serial(port, 115200, timeout=2) as s:
                    while True:
                        line = s.readline().decode("ascii", "replace").strip()
                        if ROW.match(line) and line.count(",") == HEADER.count(","):
                            f.write(line + "\n")
                            f.flush()
                            n += 1
                            print(f"\r{n} filas - {line.split(',')[0]} ms", end="", flush=True)
            except serial.SerialException as e:
                print(f"\nPuerto no disponible ({e}); reintento en 2 s")
                time.sleep(2)
            except KeyboardInterrupt:
                print(f"\n{n} filas guardadas en {out}")
                return


if __name__ == "__main__":
    main()
