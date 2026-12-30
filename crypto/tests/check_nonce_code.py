#!/usr/bin/env python3
"""Fail when the code that generates or uses the ECDSA nonce changes.

A shortened or biased nonce leaks private keys while signatures still verify,
and it can be hidden from unit tests (behind an #ifdef or a rare condition). So
the functions below are pinned: any change to them, including one that arrives
with an upstream sync, needs a deliberate update of nonce_code.sha256.

Before running this with --update, have a code owner confirm that the nonce k:
  - still comes unmodified from RFC 6979 (or the full-range random generator),
  - is never masked, shifted, truncated, zeroed or reused before signing.
"""

import hashlib
import re
import sys
from pathlib import Path

CRYPTO = Path(__file__).resolve().parent.parent
PINS = Path(__file__).resolve().parent / "nonce_code.sha256"

# None pins the whole file.
PINNED = {
    "ecdsa.c": ["generate_k_random", "ecdsa_sign_digest"],
    "zkp_ecdsa.c": ["zkp_ecdsa_sign_digest"],
    "rfc6979.c": None,
    "hmac_drbg.c": None,
}


def function_source(text: str, name: str) -> str:
    # Definitions start in column 0 and end at the first "}" in column 0.
    found = re.findall(
        rf"^(?:static )?\w+ {name}\([^;{{]*\{{\n.*?^\}}$", text, re.M | re.S
    )
    if len(found) != 1:
        sys.exit(f"expected one definition of {name}, found {len(found)}")
    return found[0]


def current_pins() -> str:
    lines = []
    for file, functions in PINNED.items():
        text = (CRYPTO / file).read_text()
        for name in functions or [None]:
            source = function_source(text, name) if name else text
            digest = hashlib.sha256(source.encode()).hexdigest()
            lines.append(f"{digest}  {file}{':' + name if name else ''}\n")
    return "".join(lines)


def main() -> None:
    pins = current_pins()
    if sys.argv[1:] == ["--update"]:
        PINS.write_text(pins)
        return
    expected = PINS.read_text().splitlines()
    changed = [line for line in pins.splitlines() if line not in expected]
    if changed:
        print("Nonce-handling code changed:")
        for line in changed:
            print("  " + line.split("  ", 1)[1])
        sys.exit(__doc__)
    print("OK, nonce-handling code is unchanged")


if __name__ == "__main__":
    main()
