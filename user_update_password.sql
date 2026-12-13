UPDATE users SET salt = $2, pass_hash = $3, iterations = $4 WHERE login = $1;
