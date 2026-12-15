SELECT setval(pg_get_serial_sequence('incidents', 'id'), coalesce(max(id), 1), max(id) IS NOT NULL)
FROM incidents;
