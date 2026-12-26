#!/usr/bin/env python3
"""Zero-dependency smoke tests for the bundled desktop protocol simulator."""
from simulator_pc import Simulator, normalize, frame


def main():
    assert normalize("João & Música") == "JOAO MUSICA"
    assert frame("ASTRA") == "ASTRA     "
    assert frame("12345678901") == "1234567890"

    s = Simulator()
    assert s.command("PING") == "PONG"
    assert s.command("HELLO|1").startswith("HELLO|ASTRA_ZT_TID|")
    assert s.command("TEXT|ASTRA ZT") == "OK|TEXT"
    assert s.text == "ASTRA ZT"
    assert s.command("MEDIA|PLAY|LINKIN PARK|NUMB") == "OK|MEDIA"
    assert s.text == "LINKIN PARK - NUMB"
    assert "BUS=MOCK" in s.command("STATUS")
    assert "PHYSICAL=MOCK" in s.command("AA|AUTO")
    assert s.command("CLEAR") == "OK|CLEAR"
    print("OK: ASTRA ZT V0.4.0 simulator smoke tests passed")


if __name__ == "__main__":
    main()
