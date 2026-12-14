# Tests voor DF-06. Elke test geeft een kleine Dockerfile als input, in dezelfde vorm
# als Conftest hem maakt, en telt alleen de meldingen die met DF-06 beginnen.
package dockerfile

import rego.v1

df06_messages(dockerfile) := {msg |
	messages := deny with input as dockerfile
	some msg in messages
	startswith(msg, "DF-06")
}

# Zoals fixture DF-06_conform: ENV en ARG met gewone namen.
test_df06_conform_ordinary_names if {
	count(df06_messages([
		{"Cmd": "arg", "Value": ["APP_VERSION=1.0.0"]},
		{"Cmd": "env", "Value": ["APP_PORT", "8000", "="]},
	])) == 0
}

# Zoals fixture DF-06_fout_a: ENV met PASSWORD in de naam.
test_df06_fout_env if {
	df06_messages([{"Cmd": "env", "Value": ["DB_PASSWORD", "changeme", "="]}]) == {`DF-06: de naam "DB_PASSWORD" in ENV lijkt op een geheim [plek: ENV #1]`}
}

# Zoals fixture DF-06_fout_b: ARG met TOKEN in de naam.
test_df06_fout_arg if {
	df06_messages([{"Cmd": "arg", "Value": ["API_TOKEN"]}]) == {`DF-06: de naam "API_TOKEN" in ARG lijkt op een geheim [plek: ARG #1]`}
}

# Bij een ARG met waarde telt alleen het deel vóór de "=".
test_df06_fout_arg_with_value if {
	count(df06_messages([{"Cmd": "arg", "Value": ["GITHUB_TOKEN=abc"]}])) == 1
}

test_df06_fout_lowercase_name if {
	count(df06_messages([{"Cmd": "env", "Value": ["db_password", "x", "="]}])) == 1
}

# ENV met twee variabelen: de tweede naam telt ook.
test_df06_fout_second_variable_in_env if {
	count(df06_messages([{"Cmd": "env", "Value": ["A", "1", "=", "WEBHOOK_URL", "x", "="]}])) == 1
}

# Alleen de naam telt, niet de waarde.
test_df06_conform_secret_word_only_in_value if {
	count(df06_messages([{"Cmd": "env", "Value": ["MODE", "password", "="]}])) == 0
}

# Twee woorden in één naam geven één melding, niet twee.
test_df06_fout_two_words_one_message if {
	count(df06_messages([{"Cmd": "env", "Value": ["SECRET_TOKEN", "x", "="]}])) == 1
}
