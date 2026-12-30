#!/bin/sh
# Regenerates assets/models/pc.{obj,mtl} and renders assets/icon.png and assets/icon-large.png with Blender.
set -eu
cd "$(dirname "$0")/.."
BLENDER=${BLENDER:-$(command -v blender || echo /Applications/Blender.app/Contents/MacOS/Blender)}
python3 tools/models.py
"$BLENDER" -b -P sdk/tools/render_models.py -- --models assets/models --output assets --as-icon pc
