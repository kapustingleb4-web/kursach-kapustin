DELETE FROM web_sessions WHERE user_id = (SELECT id FROM users WHERE login = $1);
