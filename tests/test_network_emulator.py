#!/usr/bin/env python3
"""Compatibility entry point for the shared real-service integration fixture."""
from pathlib import Path
import subprocess
import sys

project = Path(__file__).resolve().parents[1]
args = [sys.executable, str(project / 'player_common/tests/player_network_integration.py'),
        'UzeMOD', '--project', str(project)]
for arg in sys.argv[1:]:
    if arg == '--full':
        continue  # The shared fixture always downloads the complete bundled MOD.
    if arg.startswith('--cancel-'):
        args.extend(['--cancel', arg[len('--cancel-'):]])
    else:
        args.append('--corrupt' if arg == '--corrupt-first-read' else arg)
raise SystemExit(subprocess.call(args))
