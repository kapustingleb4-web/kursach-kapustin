UPDATE incidents
SET title = $2, description = coalesce($3, ''), category_id = $4, severity_id = $5, status_id = $6,
    detected_at = to_timestamp($7, 'YYYY-MM-DD HH24:MI'), asset = coalesce($8, ''),
    reporter = coalesce($9, ''), assignee = coalesce($10, ''), resolution = coalesce($11, '')
WHERE id = $1;
