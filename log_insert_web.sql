INSERT INTO audit_log(user_id, action) VALUES ((SELECT id FROM users WHERE login = %s), %s);
