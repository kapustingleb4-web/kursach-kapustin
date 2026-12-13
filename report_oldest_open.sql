SELECT i.id, to_char(i.detected_at, 'YYYY-MM-DD HH24:MI')
FROM incidents i JOIN statuses s ON s.id = i.status_id
WHERE s.is_open
ORDER BY i.detected_at, i.id
LIMIT 1;
