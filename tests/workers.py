"""Check that scheduling the same cohort across workers preserves the CSV."""
import subprocess
import sys

def run(jobs):
    return subprocess.check_output([sys.argv[1], '--balance', 'medium', '--runs', '4',
                                    '--minutes', '2', '--cycle', '30,30,30', '--jobs', str(jobs)])

serial = run(1)
if len(serial.splitlines()) != 5 or serial != run(3):
    sys.exit('Expected four identical ordered rows with one and three workers.')
