#!/usr/bin/env python3
"""Load Swish's run log into SQLite so it can be queried.

    python3 scripts/swish_logdb.py [log] [db]      defaults: the app's swish.log and swish.db beside it
    sqlite3 ~/Library/Caches/Swish/swish.db "select mph, rpm, gear, needle_speed from drive where run = (select max(id) from runs)"

Each call adds the log as one run (skipped if that file, by modification time, is already in). Tables:
runs(id, mtime, path, lines); lines(run, n, tag, text); nums(run, n, tag, key, value) for every key=number in a
line; texts(run, n, tag, key, value) for key=word. View drive: one row per "[drive]" line (mph, rpm, gear,
needle_speed, needle_rpm, profile). Standard library only.
"""
import os
import re
import sqlite3
import sys

home = os.path.expanduser("~")
cache = os.path.join(home, "Library/Caches/Swish") if sys.platform == "darwin" else os.path.join(home, ".cache/Swish")
log = sys.argv[1] if len(sys.argv) > 1 else os.path.join(cache, "swish.log")
db = sqlite3.connect(sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(log), "swish.db"))
db.executescript("""
create table if not exists runs(id integer primary key, mtime real, path text, lines integer, unique(mtime, path));
create table if not exists lines(run integer, n integer, tag text, text text);
create table if not exists nums(run integer, n integer, tag text, key text, value real);
create table if not exists texts(run integer, n integer, tag text, key text, value text);
create index if not exists nums_i on nums(run, tag, key);
create view if not exists drive as
  select l.run, l.n,
    max(case when key = 'mph' then value end) mph, max(case when key = 'rpm' then value end) rpm,
    max(case when key = 'gear' then value end) gear,
    max(case when key = 'needle_speed' then value end) needle_speed,
    max(case when key = 'needle_rpm' then value end) needle_rpm,
    (select value from texts t where t.run = l.run and t.n = l.n and t.key = 'profile') profile
  from lines l join nums using (run, n) where l.tag = 'drive' group by l.run, l.n;
""")
mtime = os.path.getmtime(log)
if db.execute("select 1 from runs where mtime = ? and path = ?", (mtime, log)).fetchone():
    raise SystemExit(f"{log}: already loaded")
ansi, tagged = re.compile(r"\x1b\[[0-9;]*m"), re.compile(r"^\[(\w+)\]\s*(.*)$")
pair = re.compile(r"(\w+)=\s*([^\s,]+(?: [A-Z][\w ]*?)?)(?=\s+\w+=|\s*$)")  # value may be words, as in profile=Durango SRT Hellcat
with open(log, errors="replace") as f:
    rows = [ansi.sub("", line).rstrip("\n") for line in f]
run = db.execute("insert into runs(mtime, path, lines) values(?, ?, ?)", (mtime, log, len(rows))).lastrowid
for n, text in enumerate(rows):
    m = tagged.match(text)
    tag, body = (m.group(1), m.group(2)) if m else ("", text)
    db.execute("insert into lines values(?, ?, ?, ?)", (run, n, tag, body))
    for key, value in pair.findall(body):
        try:
            db.execute("insert into nums values(?, ?, ?, ?, ?)", (run, n, tag, key, float(value.split("/")[0])))
        except ValueError:
            db.execute("insert into texts values(?, ?, ?, ?, ?)", (run, n, tag, key, value))
db.commit()
print(f"run {run}: {len(rows)} lines from {log}")
for row in db.execute("select tag, count(*) from lines where run = ? group by tag order by 2 desc limit 6", (run,)):
    print(f"  [{row[0] or 'untagged'}] {row[1]}")
