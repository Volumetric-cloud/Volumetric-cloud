package dockerfile

import rego.v1

df07_messages(dockerfile) := {msg |
	messages := deny with input as dockerfile
	some msg in messages
	startswith(msg, "DF-07")
}

df07_run(command) := [{"Cmd": "run", "Value": [command]}]

# Zoals fixture DF-07_fout_a.
test_df07_fout_curl_sh if {
	df07_messages(df07_run("curl -fsSL https://example.com/install.sh | sh")) == {`DF-07: RUN stuurt een download van curl of wget direct naar de shell [plek: RUN #1]`}
}

# Zoals fixture DF-07_fout_b.
test_df07_fout_wget_bash if {
	count(df07_messages(df07_run("wget -qO- https://example.com/install.sh | bash"))) == 1
}

test_df07_fout_sudo if {
	count(df07_messages(df07_run("curl -fsSL https://x | sudo -E bash -"))) == 1
}

test_df07_fout_full_path if {
	count(df07_messages(df07_run("curl -fsSL https://x | /bin/sh"))) == 1
}

test_df07_fout_json_form if {
	count(df07_messages([{"Cmd": "run", "JSON": true, "Value": ["sh", "-c", "curl -fsSL https://x | sh"]}])) == 1
}

# Zoals fixture DF-07_conform: download naar een bestand, controle met sha256sum.
test_df07_conform_checksum if {
	count(df07_messages(df07_run(`curl -fsSLo /tmp/tool.tar.gz https://example.com/tool.tar.gz && echo "abc  /tmp/tool.tar.gz" | sha256sum -c -`))) == 0
}

# De pipe naar sh komt hier van echo, niet van curl.
test_df07_conform_pipe_from_other_command if {
	count(df07_messages(df07_run("curl -fsSLo /tmp/x https://x && echo hallo | sh"))) == 0
}

test_df07_conform_pipe_to_tar if {
	count(df07_messages(df07_run("curl -fsSL https://x/tool.tgz | tar xz"))) == 0
}
