const fs = require('node:fs');
const crypto = require('node:crypto');
const {query, transaction} = require('./database');
const {call, rows, check, validate} = require('./bridge');
const examples = require('../demo/demo.json');
const flags = '; Path=/; HttpOnly; SameSite=Strict' +
  (process.env.RENDER || process.env.DATABASE_URL ? '; Secure' : '');

function hash(value) {
  return crypto.createHash('sha256').update(value).digest('hex');
}

async function authorize(data, user, token, res) {
  const {op, pwd, old} = data;
  const name = op === 'password' ? user : data.name;
  check(typeof name === 'string' && /^[A-Za-z0-9_]{1,32}$/.test(name),
    'Логин — от 1 до 32 латинских букв, цифр или знаков подчёркивания.');
  check(typeof pwd === 'string' && [...pwd].length >= 6 && [...pwd].length <= 64,
    'Пароль должен содержать от 6 до 64 символов.');
  if (op === 'password') check(typeof old === 'string');
  await call(op, name, op === 'password' ? [old, pwd] : [pwd]);
  const key = crypto.randomBytes(32).toString('base64url');
  await transaction(async db => {
    await query('session_clean', [], db);
    if (op === 'password') await query('session_revoke', [name], db);
    if (token) await query('session_delete', [hash(token)], db);
    await query('session_create', [hash(key), name], db);
  });
  res.setHeader('Set-Cookie', 'sid=' + key + flags);
  return {user: name};
}

async function readCopy(name) {
  const result = await query('file_read', [name]);
  check(result.rowCount, 'Сначала создайте копию или список.');
  return result.rows[0].content;
}

async function api(data, token, res) {
  check(data && typeof data.op === 'string');
  const op = data.op;
  const user = token ? (await query('session_user', [hash(token)])).rows[0]?.login || '' : '';
  if (op === 'state') return {user, configured: !!user || (await call('configured')).toString() === '1'};
  if (!user && op !== 'login' && op !== 'register') {
    res.statusCode = 401;
    return {error: 'Войдите снова.'};
  }
  switch (op) {
    case 'register':
    case 'login':
    case 'password':
      return authorize(data, user, token, res);
    case 'logout':
      await query('session_delete', [hash(token)]);
      res.setHeader('Set-Cookie', 'sid=; Max-Age=0' + flags);
      await call(op, user);
      break;
    case 'list':
    case 'log':
      return rows(await call(op, user), op === 'log');
    case 'save':
      validate(data.row);
      await call(op, user, data.row);
      break;
    case 'delete':
      check(Number.isInteger(data.id) && data.id > 0 && data.id <= 2147483647);
      await call(op, user, [data.id]);
      break;
    case 'demo':
      await call(op, user, examples.flat());
      break;
    case 'backup':
    case 'urgent': {
      const copy = await call(op, user);
      const backup = op === 'backup';
      await transaction(async db => {
        await query('file_save', [backup ? 'backup.dat' : 'critical.dat', copy], db);
        await query('log_insert_web', [user, backup ? 'Создана резервная копия' : 'Сохранён список срочных'], db);
      });
      break;
    }
    case 'snapshot':
      return rows(await call(op, user, [], await readCopy('critical.dat')));
    case 'preview':
    case 'restore': {
      const copy = await readCopy('backup.dat');
      const digest = hash(copy);
      if (op === 'preview') return {count: Number(await call(op, user, [], copy)), digest};
      check(data.digest === digest, 'Копия изменилась. Подтвердите восстановление заново.');
      await call(op, user, [], copy);
      break;
    }
    default:
      check(false, 'Неизвестная операция.');
  }
  return {};
}

const files = new Map([
  ['/', ['index.html', 'text/html']],
  ['/style.css', ['style.css', 'text/css']],
  ['/app.js', ['app.js', 'text/javascript']]
]);

async function app(req, res) {
  res.setHeader('Cache-Control', 'no-store');
  res.setHeader('X-Content-Type-Options', 'nosniff');
  res.setHeader('Content-Security-Policy', "default-src 'self'; frame-ancestors 'none'; object-src 'none'; base-uri 'none'");
  try {
    if (req.method === 'GET' && files.has(req.url)) {
      const [name, mime] = files.get(req.url);
      res.setHeader('Content-Type', mime + '; charset=utf-8');
      return res.end(fs.readFileSync('frontend/' + name));
    }
    if (req.url !== '/api' || req.method !== 'POST' || req.headers['x-app'] !== 'incidents') {
      res.statusCode = 404;
      return res.end();
    }
    res.setHeader('Content-Type', 'application/json; charset=utf-8');
    const chunks = [];
    let size = 0;
    for await (const chunk of req) {
      size += chunk.length;
      check(size <= 16384);
      chunks.push(chunk);
    }
    const token = /(?:^|;\s*)sid=([A-Za-z0-9_-]{43})(?:;|$)/.exec(req.headers.cookie || '')?.[1];
    const data = JSON.parse(Buffer.concat(chunks).toString());
    res.end(JSON.stringify(await api(data, token, res)));
  } catch (error) {
    res.statusCode = error.status === 400 || error instanceof SyntaxError ? 400 : 503;
    res.end(JSON.stringify({error: error.status === 400 ? error.message :
      res.statusCode === 400 ? 'Проверьте данные.' : 'Сервис недоступен. Проверьте подключение к базе.'}));
  }
}
module.exports = {app, api};
