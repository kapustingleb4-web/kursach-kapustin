SELECT login, salt, pass_hash, iterations FROM users WHERE login = $1;
