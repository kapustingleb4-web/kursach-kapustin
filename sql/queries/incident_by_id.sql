SELECT i.id, i.title, i.description, i.category_id, i.severity_id, i.status_id,
       to_char(i.detected_at, 'YYYY-MM-DD HH24:MI'), i.asset, i.reporter, i.assignee, i.resolution
FROM incidents i
WHERE i.id = $1;
