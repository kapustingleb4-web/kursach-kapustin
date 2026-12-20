const fs = require('node:fs');
const {Pool} = require('pg');
const pool = new Pool({connectionString: process.env.DATABASE_URL, connectionTimeoutMillis: 10000});
pool.on('error', error => console.error(error.code));

function query(name, args = [], db = pool) {
  const sql = fs.readFileSync('sql/queries/' + name + '.sql', 'utf8');
  return db.query(sql, args);
}

async function transaction(work) {
  const db = await pool.connect();
  try {
    await db.query('BEGIN');
    const result = await work(db);
    await db.query('COMMIT');
    return result;
  } catch (error) {
    await db.query('ROLLBACK');
    throw error;
  } finally {
    db.release();
  }
}
module.exports = {query, transaction, pool};
