package dockerfile

import rego.v1

df04_messages(dockerfile) := {msg |
	messages := deny with input as dockerfile
	some msg in messages
	startswith(msg, "DF-04")
}

df04_add(values) := [{"Cmd": "add", "Value": values}]

# Zoals fixture DF-04_conform_a: alleen COPY.
test_df04_conform_copy_only if {
	count(df04_messages([{"Cmd": "copy", "Value": ["app.py", "."]}])) == 0
}

# Zoals fixture DF-04_conform_b: ADD met een lokaal archief.
test_df04_conform_local_archive if {
	count(df04_messages(df04_add(["static.tar.gz", "/app/static/"]))) == 0
}

test_df04_conform_other_archive_types if {
	count(df04_messages(df04_add(["a.tgz", "b.tar.xz", "C.TAR", "/app/"]))) == 0
}

# Zoals fixture DF-04_fout_a: ADD met een gewoon bestand.
test_df04_fout_plain_file if {
	df04_messages(df04_add(["app.py", "."])) == {`DF-04: ADD met een bron die geen lokaal archief is; gebruik COPY [plek: ADD #1]`}
}

# Een URL telt als overtreding, ook als het een archief is.
test_df04_fout_url if {
	count(df04_messages(df04_add(["https://example.com/tool.tar.gz", "/tmp/"]))) == 1
}

# Twee bronnen waarvan één geen archief: één melding voor de hele ADD.
test_df04_fout_mixed_sources_one_message if {
	count(df04_messages(df04_add(["static.tar.gz", "app.py", "/app/"]))) == 1
}

# Een zip is geen archief dat ADD uitpakt.
test_df04_fout_zip if {
	count(df04_messages(df04_add(["site.zip", "/app/"]))) == 1
}
