#!/usr/bin/env python3
"""Launch the installed UE runtime in game mode; requires the editor plugin build."""
import subprocess
from ue_tools import ROOT, editor_command, environment

env, _ = environment()
raise SystemExit(subprocess.call(editor_command("/Game/Maps/Farm", "-game", "-Windowed", "-ResX=1600", "-ResY=1000", render=True), cwd=ROOT, env=env))
