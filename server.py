import hashlib
import os
import psycopg2
import json
import re
import secrets
import subprocess
from http.cookies import SimpleCookie
from pathlib import Path
from contextlib import contextmanager, closing

root = Path(__file__).parent
queries = Path("sql/queries")
examples = json.loads((root / 'demo.json').read_text())


@contextmanager
def transaction():
    with closing(psycopg2.connect(os.getenv('DATABASE_URL', ''))) as db:
        with db, db.cursor() as cur:
            yield cur


def execute(cur, query, *values):
    cur.execute((queries / (query + '.sql')).read_text(), values)


def token_hash(token):
    return hashlib.sha256(token.encode()).hexdigest()


def current_user(token):
    if not token:
        return ''
    with transaction() as cur:
        execute(cur, 'session_user', token_hash(token))
        row = cur.fetchone()
        return row[0] if row else ''


def read_copy(name):
    with transaction() as cur:
        execute(cur, 'file_read', name)
        row = cur.fetchone()
        check(row, 'Сначала создайте копию или список.')
        return bytes(row[0])


def call(op, user='', *args, binary=b''):
    if op == 'snapshot':
        binary = read_copy('critical.dat')
    payload = ''.join(str(x) + '\0' for x in (op, user, *args))
    result = subprocess.run(['./web-api'], input=payload.encode() + binary, stdout=subprocess.PIPE,
                            timeout=20)
    if result.returncode:
        errors = {2: 'Проверьте логин и пароль.',
                  3: 'Проверьте введённые данные и дату.',
                  4: 'Запись уже удалена.',
                  5: 'Файл отсутствует или повреждён. Сначала создайте его.',
                  6: 'Этот логин уже занят. Выберите другой.'}
        if result.returncode in errors:
            raise ValueError(errors[result.returncode])
        raise RuntimeError()
    if op in ('backup', 'urgent'):
        name = 'backup.dat' if op == 'backup' else 'critical.dat'
        with transaction() as cur:
            execute(cur, 'file_save', name, result.stdout)
            execute(cur, 'log_insert_web', user, 'Создана резервная копия' if op == 'backup' else 'Сохранён список срочных')
        return ''
    return result.stdout.decode()


def rows(op, user):
    flat = call(op, user).split('\0')[:-1]
    width = 3 if op == 'log' else 11
    data = [flat[i:i+width] for i in range(0, len(flat), width)]
    if width == 11:
        for row in data:
            for i in (0, 3, 4, 5):
                row[i] = int(row[i])
    return data


def check(ok, message='Проверьте заполнение полей.'):
    if not ok:
        raise ValueError(message)


def validate(row):
    check(isinstance(row, list) and len(row) == 11)
    for i, limit in [(0, 2147483647), (3, 7), (4, 4), (5, 4)]:
        check(type(row[i]) is int and int(i != 0) <= row[i] <= limit)
    for i, limit in [(1, 60), (2, 120), (6, 16), (7, 40), (8, 30), (9, 30), (10, 80)]:
        check(isinstance(row[i], str) and len(row[i]) <= limit and len(row[i].encode()) <= 2*limit,
              'Превышена длина поля для двоичного файла.')
    check(row[1].strip(), 'Введите название.')
    check(row[5] < 3 or row[10].strip(), 'Укажите принятые меры.')


def api(data, token, headers):
    user = current_user(token)
    op = data['op']
    if op == 'state':
        return {'user': user, 'configured': bool(user) or call('configured') == '1'}
    if op in ('register', 'login', 'password'):
        name = user if op == 'password' else data['name']
        check(re.fullmatch('[A-Za-z0-9_]{1,32}', name), 'Логин — латинские буквы, цифры и подчёркивание.')
        pwd = data['pwd']
        check(isinstance(pwd, str) and 6 <= len(pwd) <= 64, 'Пароль должен содержать от 6 до 64 символов.')
        if op == 'password':
            if not user:
                raise PermissionError()
            check(isinstance(data['old'], str))
            call(op, name, data['old'], pwd)
        else:
            call(op, name, pwd)
        key = secrets.token_urlsafe(32)
        with transaction() as cur:
            execute(cur, 'session_clean')
            if op == 'password':
                execute(cur, 'session_revoke', name)
            if token:
                execute(cur, 'session_delete', token_hash(token))
            execute(cur, 'session_create', token_hash(key), name)
        headers.append(('Set-Cookie', 'sid=' + key + '; Path=/; HttpOnly; SameSite=Strict; Secure'))
        return {'user': name}
    if not user:
        raise PermissionError()
    if op in ('list', 'log', 'snapshot'):
        return rows(op, user)
    if op in ('preview', 'restore'):
        copy = read_copy('backup.dat')
        digest = hashlib.sha256(copy).hexdigest()
        if op == 'preview':
            return {'count': int(call('preview', user, binary=copy)), 'digest': digest}
        check(data.get('digest') == digest, 'Копия изменилась. Подтвердите восстановление заново.')
        call('restore', user, binary=copy)
        return {}
    if op == 'save':
        validate(data['row'])
        call(op, user, *data['row'])
    elif op == 'delete':
        check(type(data['id']) is int and 0 < data['id'] <= 2147483647)
        call(op, user, data['id'])
    elif op == 'demo':
        call(op, user, *(v for row in examples for v in row))
    elif op in ('backup', 'urgent', 'logout'):
        if op == 'logout':
            with transaction() as cur:
                execute(cur, 'session_delete', token_hash(token))
            headers.append(('Set-Cookie', 'sid=; Max-Age=0; Path=/; HttpOnly; SameSite=Strict; Secure'))
        call(op, user)
    else:
        raise ValueError('Неизвестная операция.')
    return {}


def app(env, start):
    headers = [('Cache-Control', 'no-store'), ('X-Content-Type-Options', 'nosniff'),
               ('Content-Security-Policy', "default-src 'self'; frame-ancestors 'none'; object-src 'none'; base-uri 'none'")]
    path = env['PATH_INFO']
    files = {'/': ('index.html', 'text/html'), '/app.js': ('app.js', 'text/javascript'),
             '/style.css': ('style.css', 'text/css')}
    if path in files and env['REQUEST_METHOD'] == 'GET':
        name, mime = files[path]
        start('200 OK', headers + [('Content-Type', mime + '; charset=utf-8')])
        return [(root / name).read_bytes()]
    if path != '/api' or env['REQUEST_METHOD'] != 'POST' or env.get('HTTP_X_APP') != 'incidents':
        start('404 Not Found', headers)
        return [b'']
    try:
        size = int(env.get('CONTENT_LENGTH') or 0)
        check(0 < size <= 16384)
        data = json.loads(env['wsgi.input'].read(size))
        check(isinstance(data, dict) and '\\u0000' not in json.dumps(data))
        cookie = SimpleCookie(env.get('HTTP_COOKIE', ''))
        result = api(data, cookie['sid'].value if 'sid' in cookie else '', headers)
        status = '200 OK'
    except PermissionError:
        status, result = '401 Unauthorized', {'error': 'Войдите снова.'}
    except (KeyError, TypeError, ValueError) as error:
        status = '400 Bad Request'
        result = {'error': str(error) if type(error) == ValueError else 'Проверьте введённые данные.'}
    except (psycopg2.Error, RuntimeError, OSError, subprocess.TimeoutExpired):
        status, result = '503 Service Unavailable', {'error': 'Сервис недоступен. Проверьте подключение к базе.'}
    start(status, headers + [('Content-Type', 'application/json')])
    return [json.dumps(result).encode()]
