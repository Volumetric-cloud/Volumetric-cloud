package dockerfile

import rego.v1

df05_messages(dockerfile) := {msg |
	messages := deny with input as dockerfile
	some msg in messages
	startswith(msg, "DF-05")
}

df05_run(command) := [{"Cmd": "run", "Value": [command]}]

# Zoals fixture DF-05_conform.
test_df05_conform_no_sudo if {
	count(df05_messages(df05_run("pip install --no-cache-dir -r requirements.txt"))) == 0
}

# Een pakket dat sudo heet, is geen aanroep van sudo.
test_df05_conform_package_named_sudo if {
	count(df05_messages(df05_run("apt-get install -y sudo"))) == 0
}

# Zoals fixture DF-05_fout_a.
test_df05_fout_sudo if {
	df05_messages(df05_run("sudo pip install --no-cache-dir -r requirements.txt")) == {`DF-05: RUN roept sudo aan [plek: RUN #1]`}
}

test_df05_fout_sudo_after_and if {
	count(df05_messages(df05_run("apt-get update && sudo apt-get install -y git"))) == 1
}

test_df05_fout_json_form if {
	count(df05_messages([{"Cmd": "run", "JSON": true, "Value": ["sh", "-c", "sudo make install"]}])) == 1
}
