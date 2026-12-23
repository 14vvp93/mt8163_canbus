import csv
import sys
from datetime import datetime

TARGET = "0C 2C 64 04 24 00".split()

def check(path):
    states = []
    with open(path, encoding="utf-8-sig", newline="") as f:
        for row in csv.DictReader(f):
            if row.get("id_hex", "").upper().removeprefix("0X") != "401":
                continue
            value = row["data_hex"].strip().upper()
            if len(value) != 2:
                continue
            if not states or states[-1][0] != value:
                states.append((value, row["host_utc"]))
    best = []
    for i in range(len(states)):
        match = []
        for state, expected in zip(states[i:], TARGET):
            if state[0] != expected:
                break
            match.append(state)
        if len(match) > len(best):
            best = match
    print(path)
    print("States:", " ".join(v for v, _ in states))
    print(f"Match: {len(best)}/{len(TARGET)}")
    if best:
        start = datetime.fromisoformat(best[0][1].replace("Z", "+00:00"))
        for value, stamp in best:
            t = datetime.fromisoformat(stamp.replace("Z", "+00:00"))
            print(value, round((t-start).total_seconds()*1000), "ms")
    if len(best) < len(TARGET):
        print("Next expected:", TARGET[len(best)])

if __name__ == "__main__":
    for path in sys.argv[1:]:
        check(path)
