const fs = require('node:fs');
const {call} = require('./bridge');
const {pool, query, transaction} = require('./database');
transaction(async db => {
  for (const name of ['backup.dat', 'critical.dat']) {
    const path = '/legacy/' + name;
    if (!fs.existsSync(path)) continue;
    const copy = fs.readFileSync(path);
    await call('preview', '', [], copy);
    await query('file_import', [name, copy], db);
  }
}).finally(() => pool.end());
