INSERT INTO web_sessions(token_hash, user_id, expires_at)
VALUES ($1, (SELECT id FROM users WHERE login = $2), now() + interval '8 hours');
