INSERT INTO incidents (id, title, description, category_id, severity_id, status_id, detected_at,
                       asset, reporter, assignee, resolution, created_by)
VALUES ($12, $1, coalesce($2, ''), $3, $4, $5, to_timestamp($6, 'YYYY-MM-DD HH24:MI'),
        coalesce($7, ''), coalesce($8, ''), coalesce($9, ''), coalesce($10, ''),
        (SELECT id FROM users WHERE login = $11))
RETURNING id;
