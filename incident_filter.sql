SELECT i.id, i.title, i.description, i.category_id, i.severity_id, i.status_id,
       to_char(i.detected_at, 'YYYY-MM-DD HH24:MI'), i.asset, i.reporter, i.assignee, i.resolution
FROM incidents i
WHERE ($1::smallint IS NULL OR i.category_id = $1::smallint)
  AND ($2::smallint IS NULL OR i.severity_id >= $2::smallint)
  AND ($3::smallint IS NULL OR i.status_id = $3::smallint)
  AND ($4::date IS NULL OR i.detected_at::date >= $4::date)
  AND ($5::date IS NULL OR i.detected_at::date <= $5::date)
ORDER BY i.id;
