INSERT INTO incident_files(name, content) VALUES ($1, $2) ON CONFLICT (name) DO NOTHING;
