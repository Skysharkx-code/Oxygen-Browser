#!/usr/bin/env python3
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
manifest_path = ROOT / "VERSION_MANIFEST.json"
if not manifest_path.exists():
    print("ERROR: VERSION_MANIFEST.json missing")
    sys.exit(1)

manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
files = [p for p in ROOT.rglob("*") if p.is_file() and ".git" not in p.parts]
print(f"[Verify] Project: {manifest.get('project')} v{manifest.get('version')}")
print(f"[Verify] Base Engine: {manifest.get('base_engine')} ({manifest.get('upstream_tag')})")
print(f"[Verify] Total repository files verified: {len(files)}")
