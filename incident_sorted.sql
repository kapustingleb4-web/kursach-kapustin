SELECT i.id, i.title, i.description, i.category_id, i.severity_id, i.status_id,
       to_char(i.detected_at, 'YYYY-MM-DD HH24:MI'), i.asset, i.reporter, i.assignee, i.resolution
FROM incidents i
ORDER BY
    CASE WHEN $2 = 'asc' THEN
        CASE $1 WHEN '1' THEN lpad(i.id::text, 10, '0')
                 WHEN '2' THEN to_char(i.detected_at, 'YYYY-MM-DD HH24:MI')
                 WHEN '3' THEN i.severity_id::text
                 WHEN '4' THEN i.status_id::text
                 ELSE lower(i.title) END
    END ASC,
    CASE WHEN $2 = 'desc' THEN
        CASE $1 WHEN '1' THEN lpad(i.id::text, 10, '0')
                 WHEN '2' THEN to_char(i.detected_at, 'YYYY-MM-DD HH24:MI')
                 WHEN '3' THEN i.severity_id::text
                 WHEN '4' THEN i.status_id::text
                 ELSE lower(i.title) END
    END DESC,
    i.id;
