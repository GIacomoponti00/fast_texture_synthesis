import subprocess
import time

# Funktion zum Ausführen eines Programms mit optionalen Argumenten und Messen der Zeit
def run_and_measure(program, args=""):
    start_time = time.time()
    subprocess.run(f"{program} {args}", shell=True)
    end_time = time.time()
    return end_time - start_time

# Programme ausführen und Zeit messen
# time_v2_test = run_and_measure("./v2_test", "input/muster.jpg")
# time_v3_test = run_and_measure("./v3_test input/muster.jpg 128")
time_v11 = run_and_measure("./v11", "128")

# Ergebnisse ausgeben
# print(f"Laufzeit von v2_test: {time_v2_test:.4f} Sekunden")
# print(f"Laufzeit von v3_test: {time_v3_test:.4f} Sekunden")
print(f"Laufzeit von v11: {time_v11:.4f} Sekunden")
