SELECT v.name, count(i.id)
FROM severities v LEFT JOIN incidents i ON i.severity_id = v.id
GROUP BY v.id, v.name
ORDER BY v.id;
