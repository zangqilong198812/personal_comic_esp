"""Create a private per-checkout Wi-Fi password only on the first build."""
Import("env")
import os
import secrets
from pathlib import Path

header = Path(env.subst("$PROJECT_DIR")) / "src" / "password.h"
try:
    fd = os.open(header, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
except FileExistsError:
    pass
else:
    with os.fdopen(fd, "w", encoding="ascii") as out:
        out.write('#define AP_PASS "' + secrets.token_hex(8) + '"\n')
    print("Comic-Sense: created src/password.h locally. Do not share this file.")
