INSERT INTO incident_files(name, content) VALUES (%s, %s)
ON CONFLICT (name) DO UPDATE SET content = excluded.content;
