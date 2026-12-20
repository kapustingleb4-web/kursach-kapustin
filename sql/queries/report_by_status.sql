SELECT s.name, count(i.id)
FROM statuses s LEFT JOIN incidents i ON i.status_id = s.id
GROUP BY s.id, s.name
ORDER BY s.id;
