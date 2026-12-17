#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/video
gcc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie  video/push_presenter.c video/test_push_presenter.c -o build/video/test-push-presenter
ASAN_OPTIONS=handle_segv=0 build/video/test-push-presenter | tee build/video/push-presenter.log
python3 - <<'PY'
import hashlib,json
from pathlib import Path
names=['video/push_presenter.c','video/push_presenter.h','video/test_push_presenter.c',
 'include/presenter_mailbox.h','build/video/test-push-presenter','build/video/push-presenter.log']
report={'passed':True,'sanitizers':['address','undefined'],
 'tested_artifacts':{n:hashlib.sha256(Path(n).read_bytes()).hexdigest() for n in names}}
Path('build/video/push-presenter-results.json').write_text(json.dumps(report,indent=2)+'\n')
PY
