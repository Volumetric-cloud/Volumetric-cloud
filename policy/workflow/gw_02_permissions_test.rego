package workflow

import rego.v1

gw02_messages(workflow) := {msg |
	messages := deny with input as workflow
	some msg in messages
	startswith(msg, "GW-02")
}

# Zoals fixture GW-02_fout_a: geen permissions op workflowniveau.
test_gw02_fout_missing if {
	gw02_messages({"on": "push", "jobs": {}}) == {`GW-02: geen permissions op workflowniveau [plek: bestand]`}
}

# Alleen op jobniveau is niet genoeg.
test_gw02_fout_only_job_level if {
	count(gw02_messages({"on": "push", "jobs": {"build": {"permissions": {"contents": "read"}}}})) == 1
}

# Zoals fixture GW-02_fout_b.
test_gw02_fout_write_all if {
	gw02_messages({"permissions": "write-all"}) == {`GW-02: permissions staat op write-all [plek: permissions]`}
}

# Zoals fixture GW-02_conform.
test_gw02_conform_read_all if {
	count(gw02_messages({"permissions": "read-all"})) == 0
}

test_gw02_conform_per_scope if {
	count(gw02_messages({"permissions": {"contents": "read"}})) == 0
}

# Een lege permissions zet alle rechten uit: het veiligste wat er is.
test_gw02_conform_empty if {
	count(gw02_messages({"permissions": {}})) == 0
}
