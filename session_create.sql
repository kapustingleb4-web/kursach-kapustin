INSERT INTO web_sessions(token_hash, user_id, expires_at)
VALUES (%s, (SELECT id FROM users WHERE login = %s), now() + interval '8 hours');
