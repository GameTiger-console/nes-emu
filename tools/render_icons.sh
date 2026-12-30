#!/bin/sh
# Regenerates assets/models/nes.{obj,mtl}, renders assets/icon*.png with Blender, and updates listSprite.h.
set -eu
cd "$(dirname "$0")/.."
BLENDER=${BLENDER:-$(command -v blender || echo /Applications/Blender.app/Contents/MacOS/Blender)}
python3 tools/models.py
"$BLENDER" -b -P sdk/tools/render_models.py -- --models assets/models --output assets --as-icon nes
python3 sdk/tools/icons.py assets/generated/listSprite.h assets/icon.png
