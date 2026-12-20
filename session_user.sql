SELECT u.login FROM web_sessions s JOIN users u ON u.id = s.user_id
WHERE s.token_hash = %s AND s.expires_at > now();
