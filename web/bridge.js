const {execFile} = require('node:child_process');

function check(ok, message = 'Проверьте заполнение полей.') {
  if (!ok) throw Object.assign(new Error(message), {status: 400});
}

function validate(row) {
  check(Array.isArray(row) && row.length === 11);
  for (const [i, max] of [[0,2147483647],[3,7],[4,4],[5,4]]) {
    check(Number.isInteger(row[i]) && row[i] >= (i ? 1 : 0) && row[i] <= max);
  }
  for (const [i, limit] of [[1,60],[2,120],[6,16],[7,40],[8,30],[9,30],[10,80]]) {
    const text = row[i];
    check(typeof text === 'string' && [...text].length <= limit && Buffer.byteLength(text) <= limit * 2);
  }
  check(row[1].trim(), 'Введите название.');
  if (row[5] >= 3) check(row[10].trim(), 'Укажите принятые меры.');
}

function call(op, user = '', args = [], binary = Buffer.alloc(0)) {
  const fields = [op, user, ...args];
  check(fields.every(v => !String(v).includes('\0')));
  const input = Buffer.from(fields.join('\0') + '\0');
  const errors = {
    2: 'Проверьте логин и пароль.',
    3: 'Проверьте введённые данные и дату.',
    4: 'Запись уже удалена.',
    5: 'Файл отсутствует или повреждён.',
    6: 'Этот логин уже занят. Выберите другой.'
  };
  return new Promise((resolve, reject) => {
    const child = execFile('./web-api', [], {
      encoding: 'buffer', timeout: 20000, maxBuffer: 64 * 1024 * 1024
    }, (err, output) => {
      if (!err) return resolve(output);
      if (errors[err.code]) return reject(Object.assign(new Error(errors[err.code]), {status: 400}));
      reject(err);
    });
    child.stdin.on('error', e => { if (e.code !== 'EPIPE') reject(e); });
    child.stdin.end(Buffer.concat([input, binary]));
  });
}

function rows(bytes, log = false) {
  const fields = bytes.toString().split('\0');
  fields.pop();
  const result = [];
  const width = log ? 3 : 11;
  for (let i = 0; i < fields.length; i += width) {
    const row = fields.slice(i, i + width);
    if (!log) for (const n of [0,3,4,5]) row[n] = Number(row[n]);
    result.push(row);
  }
  return result;
}
module.exports = {call, rows, check, validate};
