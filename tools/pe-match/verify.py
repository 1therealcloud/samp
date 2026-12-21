"""Compare the sha256 of a built samp.dll with the original 0.3.DL one: verify.py <dll>. Exit code 1 when they differ."""
from pathlib import Path
import hashlib
import sys

ORIGINAL = 'bccdb297464bd382625635be25585df07a8fa6668bc0015650708e3eb4ffcd4b'

got = hashlib.sha256(Path(sys.argv[1]).read_bytes()).hexdigest()
print('sha256 %s: %s' % ('matches' if got == ORIGINAL else 'DIFFERS', got))
sys.exit(got != ORIGINAL)
