#!/bin/bash
# run.sh BIN сценарий — прогоняет программу и превращает снимки в PNG
cd "$(dirname "$0")/.."; export KB_TEST=http://127.0.0.1:8099/ KB_DIR=${KB_DIR:-/tmp/kbcfg}; mkdir -p $KB_DIR; rm -f test/shots/*.pgm
curl -s -o /dev/null http://127.0.0.1:8099/x || { (setsid python3 test/server.py >/tmp/srv.log 2>&1 &); sleep 1.5; }
NO_PROXY="127.0.0.0/8" no_proxy="127.0.0.0/8" $1 < $2
python3 - <<'P'
import glob
from PIL import Image
for f in glob.glob('test/shots/*.pgm'):Image.open(f).save(f[:-3]+'png')
P
