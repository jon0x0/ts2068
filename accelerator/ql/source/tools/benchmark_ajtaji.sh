#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
source tools/environment.sh
cargo build --offline --locked --release --manifest-path tools/arm_runner/Cargo.toml
runner=tools/arm_runner/target/release/ql-feasibility-runner
"$runner" build/ql2068.elf >build/ajtaji/rocket-arm-direct.json 2>build/ajtaji/rocket-arm-direct.log
"$runner" build/ajtaji/ql.elf >build/ajtaji/arm-direct.json 2>build/ajtaji/arm-direct.log
python3 - <<'PY'
import json
from pathlib import Path
p=Path('build/ajtaji');old=json.loads((p/'rocket-arm-direct.json').read_text());new=json.loads((p/'arm-direct.json').read_text())
report={'method':'Same ARM model, compiler and single-step synthetic loop; direct ELF execution, not ABI-2 loader or real hardware','rocket68':old,'ajtaji_c':new,'cpu_loop_speed_ratio':old['run_4096_steps_cycles']/new['run_4096_steps_cycles']}
(p/'comparison.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
PY
