import os
import psycopg2
from pathlib import Path

if not os.environ.get('REGISTRATION_CODE'):
    raise SystemExit('Set REGISTRATION_CODE')
db = psycopg2.connect(os.environ['DATABASE_URL'])
with db, db.cursor() as cur:
    cur.execute("SELECT pg_advisory_xact_lock(240715)")
    cur.execute("SELECT to_regclass('public.incidents')")
    if cur.fetchone()[0] is None:
        cur.execute(Path('sql/queries/schema.sql').read_text())
    cur.execute('CREATE TABLE IF NOT EXISTS incident_files (name text PRIMARY KEY, content bytea NOT NULL)')
db.close()
os.execlp('gunicorn', 'gunicorn', '-w', '1', '-b', '0.0.0.0:' + os.getenv('PORT','10000'), 'server:app')
