SELECT c.name, count(i.id)
FROM categories c LEFT JOIN incidents i ON i.category_id = c.id
GROUP BY c.id, c.name
ORDER BY c.id;
