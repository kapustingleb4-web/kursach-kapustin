const req = require('node:http').request('http://127.0.0.1:3000/api', {
  method: 'POST', headers: {'X-App': 'incidents', 'Content-Type': 'application/json'}
}, res => {
  let body = '';
  res.on('data', part => body += part);
  res.on('end', () => {
    if (res.statusCode !== 200 || typeof JSON.parse(body).configured !== 'boolean') process.exitCode = 1;
  });
});
req.setTimeout(4000, () => req.destroy());
req.on('error', () => process.exitCode = 1);
req.end('{"op":"state"}');
