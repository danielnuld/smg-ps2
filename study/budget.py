"""Frame budget for "smg-native's real logic + smg-ps2's renderer" (study/native-logic.md).
All inputs are measured figures in PCSX2 EE ms (sources in the notes); CONSOLE scales them to an SCPH-75001
(smg-ps2 docs/history.md: the console's EE is ~1.5-2x slower than PCSX2 says; logic 5.1 -> ~8 ms measured).
usage: python study/budget.py"""
CONSOLE = 1.5  # ponytail: one factor for logic and draw; 1.6 from smg-ps2's logic, up to 2 by its note

def fps(step_ms, draw_ms, steps=60):
    """drawn frames a second with `steps` fixed logic steps a second, or 0 if the steps alone overrun."""
    left = 1000.0 - steps * step_ms
    return min(60.0, max(0.0, left / draw_ms))  # (one draw a step at most)

CASES = {  # name: (logic step ms incl. audio / kernel, drawn-frame ms)
    "native today (t0)": (12.4, 43.6),
    "native, display lists skipped (t2): any model renderer's ceiling": (12.4, 21.6),
    "bridge: t2 remainder + smg-ps2 model submit (~4)": (12.4, 25.6),
    "bridge + smg-ps2 2D/fx too (whole draw ~6)": (12.4, 6.0),
    "same, logic at the brief's 10 ms": (10.0, 6.0),
    "smg-ps2 today, Good Egg (#494)": (3.5, 5.3),
}

if __name__ == "__main__":
    assert fps(10, 13) > 30 and fps(17, 10) == 0  # the brief's 600 ms/s + 30 x 13 ms; an overrun
    for k, (s, d) in CASES.items():
        print(f"{k:66s} PCSX2 {fps(s, d):5.1f} fps   console x{CONSOLE} {fps(s * CONSOLE, d * CONSOLE):5.1f} fps")
    for n in (30, 20):  # the logic step that leaves n draws of 6 ms (PCSX2 units), in PCSX2 / on the console
        print(f"{n} fps at full speed with a 6 ms draw needs a logic step <= {(1000 - n * 6) / 60:.1f} ms (PCSX2), "
              f"<= {(1000 - n * 6 * CONSOLE) / 60 / CONSOLE:.1f} ms of PCSX2 time for the console")
