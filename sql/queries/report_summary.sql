SELECT count(*) AS total,
       count(*) FILTER (WHERE s.is_open) AS open_total,
       count(*) FILTER (WHERE s.is_open AND i.severity_id >= 3) AS open_critical
FROM incidents i JOIN statuses s ON s.id = i.status_id;
