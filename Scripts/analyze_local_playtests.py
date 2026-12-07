#!/usr/bin/env python3
"""Analyze local playtest exports when requested; never upload or change saves."""
import argparse
from pathlib import Path
from types import SimpleNamespace
from strength_framework import analyze_command
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--input',type=Path,nargs='*');p.add_argument('--output',type=Path,default=ROOT/'Docs/Validation/playtest-feedback');p.add_argument('--include-diagnostics',action='store_true');a=p.parse_args()
inputs=a.input or [ROOT/'Saved/Playtests',Path.home()/'Library/Application Support/Epic/PigstyPanic/Saved/Playtests']
inputs=[x for x in inputs if x.exists()]
if not inputs:raise SystemExit('No local playtest exports yet; play a wave and return to the menu first.')
analyze_command(SimpleNamespace(input=inputs[0],inputs=inputs,output=a.output,include_diagnostics=a.include_diagnostics))
