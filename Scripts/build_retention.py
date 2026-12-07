"""Keep one previous installed app; failed builds never remove the active app."""
from pathlib import Path
import shutil

def prune_package_history(root):
    build=Path(root)/'Build'
    for pattern in ['Mac-previous-*','BalanceCandidate-previous-*']:
        for p in build.glob(pattern):
            if p.is_dir() and not p.is_symlink():shutil.rmtree(p)

def prune_previous_apps(root,keep=1):
    previous=Path(root)/'Build/PreviousApps'
    apps=sorted(previous.glob('*.app'),key=lambda p:p.stat().st_mtime,reverse=True)
    for p in apps[keep:]:
        if p.is_dir() and not p.is_symlink():shutil.rmtree(p)
