SELECT to_char(l.logged_at, 'YYYY-MM-DD HH24:MI'), coalesce(u.login, '-'), l.action
FROM audit_log l LEFT JOIN users u ON u.id = l.user_id
ORDER BY l.id DESC
LIMIT $1;
