#!/bin/bash
# rebuild config/game.toml: xbe_symbols output (5849 signatures tried on the 4831 image) + XbSymbolDatabase + hand-proven
# addresses + hooks. Inputs in ../analysis are made from the player's default.xbe and stay out of any repository.
set -e
cd "$(dirname "$0")/.."
SDK_DIR=sdk python ../refs/Athelas/ports/fellowship/tools/merge_ltcg.py ../analysis/game_try5849.toml ../analysis/symbols_raw.txt config/game.toml config/manual.toml
python ../tools/mktrace.py .
cat config/hooks.toml config/trace.toml >> config/game.toml
