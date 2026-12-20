import os
import psycopg2
from pathlib import Path

queries = Path('sql/queries')
db = psycopg2.connect(os.getenv('DATABASE_URL', ''))
with db, db.cursor() as cur:
    cur.execute((queries / 'init_lock.sql').read_text())
    cur.execute((queries / 'init_check.sql').read_text())
    if cur.fetchone()[0] is None:
        cur.execute(Path('sql/queries/schema.sql').read_text())
    cur.execute((queries / 'init_web.sql').read_text())
db.close()
os.execlp('gunicorn', 'gunicorn', '-w', '1', '-b', '0.0.0.0:' + os.getenv('PORT','10000'), 'server:app')
