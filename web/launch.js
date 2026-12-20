const fs = require('node:fs');
const http = require('node:http');
const {app} = require('./server');
const {query, transaction} = require('./database');

transaction(async db => {
  await query('init_lock', [], db);
  const result = await query('init_check', [], db);
  if (!result.rows[0].to_regclass) await db.query(fs.readFileSync('sql/schema.sql', 'utf8'));
  await query('init_web', [], db);
}).then(() => {
  http.createServer(app).listen(Number(process.env.PORT || 3000), '0.0.0.0');
}).catch(error => {
  console.error('Ошибка запуска', error.code);
  process.exit(1);
});
