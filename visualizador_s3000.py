#!/usr/bin/env python3
"""Visualizador SICK S3000 / ESP32, Python 3.6+ (Jetson Nano).

USB 230400 8N1. Recibe dos filas CSV por barrido validado en el ESP32:
DIST_CM,scan,d0,...,d760  y  FLAGS,scan,f0,...,f760.
No escribe comandos en el puerto. Solo adquisicion experimental, no seguridad.
"""
import argparse
import queue
import sys
import threading
import time

import numpy as np

POINTS = 761
USB_BAUD = 230400
MAX_LINE = 8192
ANGLE_DEG = -95.0 + np.arange(POINTS) * 0.25
ANGLE_RAD = np.deg2rad(ANGLE_DEG)


class ScanParser:
    """Tolera fragmentacion USB y descarta filas incompletas o fuera de rango."""
    def __init__(self):
        self.buf = bytearray()
        self.skip = False
        self.pending = None
        self.rejected = 0
        self.stats = ""

    def feed(self, data):
        for byte in data:
            if byte == 10:
                if not self.skip:
                    scan = self.parse_line(bytes(self.buf).rstrip(b'\r'))
                    if scan is not None:
                        yield scan
                self.buf.clear()
                self.skip = False
            elif not self.skip:
                if len(self.buf) < MAX_LINE:
                    self.buf.append(byte)
                else:
                    self.buf.clear()
                    self.pending = None
                    self.rejected += 1
                    self.skip = True

    def parse_line(self, raw):
        if raw.startswith(b'scan='):
            # El resumen proviene del ESP32, no del parser de la Jetson.
            self.stats = raw.decode('ascii', errors='replace')
            return None
        fields = raw.split(b',')
        tag = fields[0]
        if tag not in (b'DIST_CM', b'FLAGS'):
            return None  # Mensajes de arranque, etc.
        if len(fields) != POINTS + 2:
            self.pending = None
            self.rejected += 1
            return None
        try:
            scan_id = int(fields[1])
            values = np.asarray([int(v) for v in fields[2:]], dtype=np.int64)
            limit = 8191 if tag == b'DIST_CM' else 7
            if not 0 <= scan_id <= 0xffffffff or np.any(values < 0) or np.any(values > limit):
                raise ValueError('fuera de rango')
        except (ValueError, OverflowError):
            self.pending = None
            self.rejected += 1
            return None
        if tag == b'DIST_CM':
            if self.pending is not None:
                self.rejected += 1
            self.pending = (scan_id, values)
            return None
        pending = self.pending
        self.pending = None
        if pending is None or pending[0] != scan_id:
            self.rejected += 1
            return None
        return (scan_id, pending[1], values)


def project(dist_cm, mirror=False):
    """X lateral, Y frontal; invertir X con --espejo si hace falta."""
    d = np.asarray(dist_cm, dtype=float) / 100.0
    x = d * np.sin(ANGLE_RAD)
    if mirror:
        x = -x
    return x, d * np.cos(ANGLE_RAD)


def put_latest(out, item):
    # Mantener solo la ultima captura; la GUI no debe acumular retraso.
    try:
        out.put_nowait(item)
    except queue.Full:
        try:
            out.get_nowait()
        except queue.Empty:
            pass
        out.put_nowait(item)


def read_serial(port, stop, out, errors, counters):
    parser = ScanParser()
    last_report = time.monotonic()
    count = 0
    try:
        while not stop.is_set():
            data = port.read(min(4096, port.in_waiting or 1))
            for scan_id, dist, flags in parser.feed(data):
                count += 1
                put_latest(out, (time.monotonic(), scan_id, dist, flags,
                                 count, parser.rejected))
            counters['rejected'] = parser.rejected
            now = time.monotonic()
            if now - last_report >= 5:
                if parser.stats:
                    print(parser.stats, flush=True)
                print('Jetson: barridos={} filas/pares descartados={}'.format(
                    count, parser.rejected), flush=True)
                last_report = now
    except Exception as exc:
        if not stop.is_set():
            errors.put(str(exc))


def main():
    ap = argparse.ArgumentParser(description='Visualizador 2D SICK S3000')
    ap.add_argument('--puerto', default='/dev/ttyUSB0', help='Puerto USB del ESP32')
    ap.add_argument('--alcance', type=float, default=5.0, help='Alcance visible en metros (solo grafico)')
    ap.add_argument('--espejo', action='store_true', help='Invierte el sentido del eje lateral X')
    ap.add_argument('--ocultar-flags', action='store_true', help='No dibuja puntos con flags distintos de cero')
    args = ap.parse_args()
    if not np.isfinite(args.alcance) or args.alcance <= 0:
        ap.error('--alcance debe ser positivo y finito')
    try:
        import serial
        import matplotlib.pyplot as plt
        from matplotlib.animation import FuncAnimation
    except ImportError as exc:
        sys.exit('Falta una dependencia: {}. Instalar python3-serial, python3-numpy y python3-matplotlib.'.format(exc))
    try:
        port = serial.Serial(args.puerto, USB_BAUD, timeout=0.15,
                             rtscts=False, dsrdtr=False, xonxoff=False)
    except (serial.SerialException, OSError) as exc:
        sys.exit('No se pudo abrir {}: {}. Cerrar el monitor Arduino y revisar puerto/permisos.'.format(args.puerto, exc))

    stop = threading.Event()
    scans = queue.Queue(maxsize=1)
    errors = queue.Queue()
    counters = {'rejected': 0}
    thread = threading.Thread(target=read_serial, args=(port, stop, scans, errors, counters), daemon=True)
    try:
        print('USB {} a {} baudios. Esperando barridos...'.format(args.puerto, USB_BAUD), flush=True)
        fig, ax = plt.subplots(figsize=(10, 7))
        normal = ax.scatter([], [], s=10, label='Flags = 0')
        marked = ax.scatter([], [], s=22, marker='x', label='Flags distintos de 0')
        ax.scatter([0], [0], s=95, marker='^', label='S3000 (origen)')
        ax.axvline(0, linestyle=':', linewidth=1, alpha=.4)
        ax.set_aspect('equal', adjustable='box')
        ax.set_xlim(-args.alcance, args.alcance)
        ax.set_ylim(-0.12 * args.alcance, args.alcance)
        ax.set_xlabel('X lateral (m)')
        ax.set_ylabel('Y frontal (m)')
        ax.set_title('SICK S3000 | 190 grados | 0,25 grados/punto')
        ax.grid(alpha=.25)
        ax.legend(loc='upper right')
        status = fig.text(.02, .04, 'Esperando barridos del ESP32...', fontsize=10)
        fig.subplots_adjust(bottom=.17)
        state = {'last': None, 'error': None}
        empty = np.empty((0, 2))

        def update(_frame):
            try:
                state['error'] = errors.get_nowait()
            except queue.Empty:
                pass
            try:
                state['last'] = scans.get_nowait()
            except queue.Empty:
                pass
            last = state['last']
            if state['error'] or last is None or time.monotonic() - last[0] > 2.0:
                normal.set_offsets(empty)
                marked.set_offsets(empty)
                if state['error']:
                    status.set_text('Error USB: ' + state['error'])
                else:
                    status.set_text('Sin barridos recientes | descartes CSV: {}'.format(counters['rejected']))
                return normal, marked, status
            _, scan_id, dist, flags, count, rejected = last
            x, y = project(dist, args.espejo)
            nonzero = dist > 0
            a = nonzero & (flags == 0)
            b = nonzero & (flags != 0)
            normal.set_offsets(np.column_stack((x[a], y[a])))
            marked.set_offsets(empty if args.ocultar_flags else np.column_stack((x[b], y[b])))
            status.set_text('Scan: {} | recibidos: {} | descartes CSV: {}\n'
                            'Centro: {} cm (flag {}) | flags != 0: {} | ceros: {}'.format(
                                scan_id, count, counters['rejected'], dist[380], flags[380],
                                np.count_nonzero(flags), np.count_nonzero(~nonzero)))
            return normal, marked, status

        thread.start()
        animation = FuncAnimation(fig, update, interval=80, blit=False)
        # Conservar la referencia a animation hasta el cierre de la ventana.
        plt.show()
    except KeyboardInterrupt:
        pass
    finally:
        stop.set()
        if thread.is_alive():
            thread.join(timeout=1.0)
        port.close()
    print('Puerto cerrado.')


if __name__ == '__main__':
    main()
