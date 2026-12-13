SELECT to_char(detected_at, 'YYYY-MM') AS month, count(*)
FROM incidents
GROUP BY month
ORDER BY month;
