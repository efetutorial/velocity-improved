#!/usr/bin/env python3
"""Run native movement regressions without the Windows game runtime."""

import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PROTO = ROOT / 'cs2/velocity-cs2/project/utilities/proto'

with tempfile.TemporaryDirectory(prefix='velocity-movement-tests-') as temporary:
    build = Path(temporary)
    # Compile the actual portable protocol declarations/implementation; only
    # strip the Windows module prelude, which these accessors do not depend on.
    declarations = (PROTO / 'proto.cppm').read_text()
    declarations = declarations.split('export {', 1)[1].rsplit('}', 1)[0]
    (build / 'velocity_test_proto.h').write_text(
        '#pragma once\n#include <cstddef>\n#include <cstdint>\n' + declarations)
    implementation = (PROTO / 'proto.cc').read_text()
    implementation = implementation[implementation.index('namespace proto {'):]
    (build / 'proto.cc').write_text(
        '#include "velocity_test_proto.h"\n' + implementation)

    compiler = os.environ.get('CXX', 'c++')
    flags = ['-std=c++20', '-Wall', '-Wextra', '-Werror',
             '-fsanitize=address,undefined', '-g']
    for name, extras in [('antiaim_movement_test', []),
                         ('subtick_movement_test', [build / 'proto.cc'])]:
        executable = build / name
        subprocess.run([compiler, *flags, '-I', str(build),
                        str(ROOT / 'tests' / (name + '.cc')),
                        *map(str, extras), '-o', str(executable)], check=True)
        subprocess.run([str(executable)], check=True)
